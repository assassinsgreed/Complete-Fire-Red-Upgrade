#include "defines.h"
#include "defines_battle.h"
#include "../include/battle_anim.h"
#include "../include/battle_string_ids.h"
#include "../include/string_util.h"
#include "../include/text.h"

#include "../include/new/battle_message_merge.h"
#include "../include/new/battle_script_util.h"
#include "../include/new/battle_strings.h"
#include "../include/new/battle_util.h"
#include "../include/new/general_battle_strings.h"
#include "../include/new/general_bs_commands.h"
/*
battle_message_merge.c
	holds back stat change messages and animations until the script moves on to something else, then
	plays each Pokemon's animation with one combined message printing alongside it ("Cloyster's Defense
	and Sp. Def fell!"). Also lets status and item scripts print their message during their animation.

	The hold-back is driven by the battle script dispatcher: before running a command, if anything is
	held back and the command isn't one that only continues the same stat change, everything held back
	plays first. That keeps message order intact for every script without editing them.

	All text goes through the battlers' controllers, so link battles show it on both GBAs. A message that
	prints during an animation is sent to a battler whose controller the animation doesn't use; the
	script then keeps running with only that controller's busy bits ignored, until the next waitmessage.
*/

#define MERGE_MAX_EVENTS ARRAY_COUNT(((struct NewBattleStruct*) 0)->msgMerge.events)
#define MERGE_MAX_GROUPS ARRAY_COUNT(((struct NewBattleStruct*) 0)->msgMerge.groups)
#define MERGE_MAX_UNIT_ANIMS ARRAY_COUNT(((struct NewBattleStruct*) 0)->msgMerge.unitAnims)
#define MERGE_MAX_TOKENS 36 //All 7 stats on two Pokemon with an adverb needs 32; AddToken drops anything past this
#define MERGE_TEXT_FONT 1
#define MERGE_LINE_WIDTH 216 //Message window is 28 tiles with text starting 2 px in
#define MERGE_MESSAGE_DELAY 0x40 //Same as the DELAY_1SECOND the scripts wait after each stat message
#define MAIN_STATS_MASK (gBitTable[STAT_STAGE_ATK] | gBitTable[STAT_STAGE_DEF] | gBitTable[STAT_STAGE_SPEED] | gBitTable[STAT_STAGE_SPATK] | gBitTable[STAT_STAGE_SPDEF])
#define SHARED_STAT_ANIM_FLAG 0x8000 //Set in a stats change anim's argument; travels to both GBAs with it
#define NO_BANK 0xFF
#define FITS_ONE_LINE 0xFF
#define DOESNT_FIT 0xFE

//Bits a battler occupies in gBattleExecBuffer: its own bit, one per linked player, and the link "sent" bit
#define BANK_EXEC_MASK(bank) (0x10001111 << (bank))

enum
{
	TEXT_NOT_STARTED,
	TEXT_SHOWING,
	TEXT_DONE,
};

enum
{
	TOKEN_TEXT,
	TOKEN_SPACE, //Where a line may break
	TOKEN_NAME,
	TOKEN_NAME_WITH_PREFIX,
};

struct MergeToken
{
	u8 kind;
	u8 bank;
	const u8* text;
};

//Names travel as text buffers so each GBA expands them from its own side ("The opposing X" vs "X")
struct NameSlots
{
	u8 bank[3];
	bool8 withPrefix[3];
	u8 count;
	bool8 overflow; //A fourth name was needed
};

extern const u8 gText_MsgMerge_Possessive[];
extern const u8 gText_MsgMerge_And[];
extern const u8 gText_MsgMerge_Stats[];
extern const u8 DrasticallyString[]; //Adverbs end in a space
extern const u8 SeverelyString[];
#define sBattleStringsTable ((const u8* const*) 0x83FDF3C) //gBattleStringsTable, indexed by string id - BATTLESTRINGS_ID_ADDER
#define BATTLE_STRING(id) (sBattleStringsTable[(id) - BATTLESTRINGS_ID_ADDER])

extern void TryReactiveIntimidatePopUp(void);

#define gStatUpStringIds ((const u16*) 0x83FE57C)
#define gStatDownStringIds ((const u16*) 0x83FE588)
#define gBattleAnimArgumentPtr (*(u16**) ((*(u8**) 0x2024018) + 8)) //&gBattleSpritesDataPtr->animationData->animArg

static const u8 sText_Comma[] = {CHAR_COMMA, EOS};
static const u8 sNameSlotPlaceholders[] = {B_TXT_BUFF1, B_TXT_BUFF2, B_TXT_BUFF3};

static const u8 sStatListOrder[] =
{
	STAT_STAGE_ATK,
	STAT_STAGE_DEF,
	STAT_STAGE_SPATK,
	STAT_STAGE_SPDEF,
	STAT_STAGE_SPEED,
	STAT_STAGE_ACC,
	STAT_STAGE_EVASION,
};

//This file's functions:
static bool8 TryRunMessageMerge(void);
static void StartFlush(void);
static bool8 TryOverlapStatusMessage(void);
static bool8 CanRunUnderPendingWait(u8 opcode);
static bool8 InSpreadMoveTargetLoop(void);
static bool8 IsBatchableCommand(const u8* instr);
static bool8 CanQueueStatMessage(const u16* table);
static void StepFlush(void);
static void BeginUnit(void);
static void TryShareStatAnim(void);
static void AddMessageToGroups(u8 bank, u8 statId, s8 amount);
static void SplitOversizedGroups(void);
static u8 TokenizeGroup(const struct MessageMergeGroup* group, struct MergeToken* tokens);
static u8 FindLineBreak(const struct MergeToken* tokens, u8 numTokens);
static bool8 SendNextMergedMessage(void);
static bool8 MessageDelayDone(u16 delay);
static u32 PrintBankMask(void);
static u8 GetWindowBanks(const u8* instr, bool8 untilPendingWaitEnds, u8* avoidBanks);
static bool8 RequestConcurrentPrint(u8 busyBanks, u8 avoidBanks, u8 preferredBank);

bool8 MessageMergeActive(void)
{
	#ifdef MERGE_BATTLE_MESSAGES
	//The tutorial controllers react to specific string ids (Oak explains the stat-change one)
	return gNewBS != NULL
		&& !(gBattleTypeFlags & (BATTLE_TYPE_OAK_TUTORIAL | BATTLE_TYPE_OLD_MAN | BATTLE_TYPE_POKE_DUDE));
	#else
	return FALSE;
	#endif
}

static u32 PrintBankMask(void)
{
	u8 printBank = gNewBS->msgMerge.printBank;
	return (printBank == 0) ? 0 : BANK_EXEC_MASK(printBank - 1);
}

//A command in the window of a message printing during an animation runs as if the printing
//controller were idle; GetWindowBanks made sure it doesn't send anything to that controller.
static void RunCommandUnderConcurrentPrint(void)
{
	u32 mask = PrintBankMask();
	u32 printBits = gBattleExecBuffer & mask;

	gBattleExecBuffer &= ~mask;
	gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]();
	gBattleExecBuffer |= printBits;
}

//waitmessage, and a waitconcurrentprint for the battler that's printing, wait on the printing
//controller, so they can't run with its busy bits ignored
static bool8 WaitsForPrintBank(const u8* instr)
{
	if (instr[0] == 0x12) //waitmessage
		return TRUE;

	return instr[0] == 0xFF && instr[1] == 0x3A //waitconcurrentprint
		&& GetBankForBattleScript(instr[2]) + 1 == gNewBS->msgMerge.printBank;
}

static void DispatchBattleScriptCommand(void)
{
	u32 mask;

	if (TryRunMessageMerge())
		return;

	mask = MessageMergeActive() ? PrintBankMask() : 0;
	if (mask != 0 && !WaitsForPrintBank(gBattlescriptCurrInstr))
	{
		if ((gBattleExecBuffer & ~mask) == 0)
			RunCommandUnderConcurrentPrint();
	}
	else if (gBattleExecBuffer == 0)
		gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]();
}

static void SetInHookedDispatcher(bool8 inside)
{
	if (gNewBS != NULL)
		gNewBS->msgMerge.inHookedDispatcher = inside;
}

void RunBattleScriptCommands(void)
{
	SetInHookedDispatcher(TRUE);
	DispatchBattleScriptCommand();
	SetInHookedDispatcher(FALSE);
}

void RunBattleScriptCommands_PopCallbacksStack(void)
{
	if (gCurrentActionFuncId == ACTION_TRY_FINISH || gCurrentActionFuncId == ACTION_FINISHED)
	{
		if (BATTLE_CALLBACKS_STACK->size != 0)
			BATTLE_CALLBACKS_STACK->size--;
		gBattleMainFunc = BATTLE_CALLBACKS_STACK->function[BATTLE_CALLBACKS_STACK->size];
	}
	else
		RunBattleScriptCommands();
}

static bool8 TryRunMessageMerge(void)
{
	struct MessageMergeState* state;
	u32 printMask;

	if (!MessageMergeActive())
		return FALSE;

	state = &gNewBS->msgMerge;
	printMask = PrintBankMask();

	if (printMask != 0 && !(gBattleExecBuffer & printMask) && state->framesSinceTextDone < 0xFFFF)
		state->framesSinceTextDone++;

	if (state->flushing)
	{
		StepFlush();
		return TRUE;
	}

	if ((gBattleExecBuffer & ~printMask) != 0)
		return FALSE;

	if (state->pendingWait && !CanRunUnderPendingWait(gBattlescriptCurrInstr[0]))
	{
		if (!WaitForConcurrentText(state->pendingWaitDelay))
			return TRUE;
		state->pendingWait = FALSE;
	}

	if (gBattleExecBuffer != 0) //A message is printing during an animation
		return FALSE;

	if (state->numEvents == 0)
	{
		if (!state->concurrentText && !state->pendingWait)
			return TryOverlapStatusMessage();
		return FALSE;
	}

	if (gBattlescriptCurrInstr[0] == 0x10 //printstring
	&& T1_READ_16(gBattlescriptCurrInstr + 1) == STRINGID_EMPTYSTRING3
	&& InSpreadMoveTargetLoop())
	{
		//BattleScript_FlushMessageBox between a status move's targets. The merged message
		//replaces the box contents anyway, and printing would force the held messages out.
		gBattlescriptCurrInstr += 3;
		return TRUE;
	}

	if (IsBatchableCommand(gBattlescriptCurrInstr))
		return FALSE;

	StartFlush();
	StepFlush();
	return TRUE;
}

static void StartFlush(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;

	//BufferStringBattle copies each print's text buffers and loader into the globals when the
	//controller runs it, so the merged prints' names would leak into the script's next print
	Memcpy(state->savedTextBuffs[0], gBattleTextBuff1, TEXT_BUFF_ARRAY_COUNT);
	Memcpy(state->savedTextBuffs[1], gBattleTextBuff2, TEXT_BUFF_ARRAY_COUNT);
	Memcpy(state->savedTextBuffs[2], gBattleTextBuff3, TEXT_BUFF_ARRAY_COUNT);
	state->savedStringLoader = gBattleStringLoader;

	state->flushing = TRUE;
	state->flushPos = 0;
	state->savedActiveBattler = gActiveBattler;
	BeginUnit();
}

//A move hitting both foes (Growl, Snarl) runs its script once per target with moveend in between.
//While that loop runs, the per-target steps can pass too, so both targets' changes merge.
//Their hit results print as they come; the merged stat changes show after.
static bool8 InSpreadMoveTargetLoop(void)
{
	return gBattleTypeFlags & BATTLE_TYPE_DOUBLE
		&& gCurrentTurnActionNumber < gBattlersCount //Past the last action (end turn), the index reads into gBanksByTurnOrder
		&& gCurrentActionFuncId == ACTION_RUN_BATTLESCRIPT
		&& gActionsByTurnOrder[gCurrentTurnActionNumber] == ACTION_USE_MOVE
		&& !(gHitMarker & HITMARKER_UNABLE_TO_USE_MOVE)
		&& GetBaseMoveTarget(gCurrentMove, gBankAttacker) & MOVE_TARGET_SPREAD;
}

//Called from PrepareStringBattle before anything is sent. If stat messages are held, the print
//waits until they've shown; it's sent then, from the same state.
//Not during a spread move's target loop: there the print is the next target's hit result
//(effectiveness, crit, substitute), which belongs before the merged stat changes, like in later games.
//Not outside the replaced dispatchers either: only they step the flush, so the print would never go out.
bool8 HoldPrintForMessageMerge(u16 stringId, u8 bank)
{
	struct MessageMergeState* state;

	if (!MessageMergeActive())
		return FALSE;

	state = &gNewBS->msgMerge;
	if (state->numEvents == 0 || state->flushing || state->heldPrintBank != 0
	|| !state->inHookedDispatcher || InSpreadMoveTargetLoop())
		return FALSE;

	state->heldPrintBank = bank + 1;
	state->heldPrintStringId = stringId;
	state->heldPrintLoader = gBattleStringLoader;
	StartFlush();
	return TRUE;
}

//Commands that can run between a held-back stat change and its message without the player
//noticing the delay: they only branch, set bytes, or change/announce more stats.
static bool8 IsBatchableCommand(const u8* instr)
{
	bool8 hasRoom = gNewBS->msgMerge.numEvents < MERGE_MAX_EVENTS;

	switch (instr[0]) {
		case 0x12: //waitmessage - no-op after a held-back message
		case 0x1D: //jumpifstatus2
		case 0x1E: //jumpifability
		case 0x20: //jumpifstat
		case 0x28: //goto
		case 0x29: //jumpifbyte
		case 0x2A: //jumpifhalfword
		case 0x2B: //jumpifword
		case 0x2E: //setbyte
		case 0x2F: //addbyte
		case 0x3C: //return
		case 0x41: //call
		case 0x47: //setgraphicalstatchangevalues
		case 0x89: //statbuffchange
		case 0xE1: //trygetintimidatetarget
		case 0x35: //orword
		case 0x36: //bicbyte
		case 0x37: //bichalfword
		case 0x38: //bicword
			return TRUE;
		case 0x13: //printfromtable
			return CanQueueStatMessage((const u16*) T1_READ_PTR(instr + 1));
		case 0x45: //playanimation
			return instr[2] == B_ANIM_STATS_CHANGE && hasRoom;
		case 0x48: //playstatchangeanimation
			return hasRoom;
		case 0xF8: //callasm
			return ((u32) T1_READ_32(instr + 1) & ~1) == ((u32) TryReactiveIntimidatePopUp & ~1);
		case 0xFF:
			switch (instr[1]) {
				case 0x07: //jumpifhelditemeffect
				case 0x15: //jumpifstatcanbelowered/raised
					return TRUE;
			}
			break;
	}

	if (InSpreadMoveTargetLoop())
	{
		switch (instr[0]) {
			case 0x00: //attackcanceler
			case 0x01: //accuracycheck
			case 0x02: //attackstring
			case 0x03: //ppreduce
			case 0x04: //critcalc
			case 0x05: //damagecalc
			case 0x06: //typecalc
			case 0x07: //adjustnormaldamage
			case 0x08: //adjustnormaldamage2
			case 0x0A: //waitanimation
			case 0x0B: //healthbarupdate
			case 0x0C: //datahpupdate
			case 0x0D: //critmessage
			case 0x0E: //effectivenesssound
			case 0x0F: //resultmessage
			case 0x15: //seteffectwithchance
			case 0x16: //seteffecttarget
			case 0x17: //seteffectuser
			case 0x39: //pause
			case 0x3A: //waitstate
			case 0x49: //moveend
			case 0x5C: //hitanimation
			case 0xFE: //prefaintmoveendeffects
				return TRUE;
			case 0x09: //attackanimation - only when it won't play. It replays after a Magic Bounce resets animTargetsHit.
				return gBattleScripting.animTargetsHit != 0 || gHitMarker & HITMARKER_NO_ANIMATIONS;
			case 0x19: //tryfaintmon - only a no-op while the battler still has HP
				return gBattleMons[GetBankForBattleScript(instr[1])].hp != 0;
			case 0xFF:
				if (instr[1] == 0x23) //faintpokemonaftermove
					return gBattleMons[gBankTarget].hp != 0;
				break;
		}
	}

	return FALSE;
}

void RecordStatChangeForMessage(u8 bank, u8 statId, s8 amount)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;

	state->lastChangeValid = TRUE;
	state->lastChangeBank = bank;
	state->lastChangeStat = statId;
	state->lastChangeAmount = amount;
}

//callasm from BattleScript_AttackerAbilityStatRaise. Speed Boost, Download, Intrepid Sword and Dauntless
//Shield raise the stage in C rather than through statbuffchange, so nothing recorded the change. The script
//then prints from the stat table with chooser 0, which is the string it used to print (0xD5) when the
//message doesn't merge.
void RecordAbilityStatRaiseForMessage(void)
{
	u8 statChanger = gBattleScripting.statChanger;
	s8 amount = GET_STAT_BUFF_VALUE(statChanger);

	if (statChanger & STAT_BUFF_NEGATIVE)
		amount = -amount;

	RecordStatChangeForMessage(gBankAttacker, GET_STAT_BUFF_ID(statChanger), amount);
	gBattleCommunication[MULTISTRING_CHOOSER] = 0;
}

static bool8 CanQueueStatMessage(const u16* table)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;

	//Only the replaced dispatchers step the flush, so anything queued elsewhere would never show
	return MessageMergeActive()
		&& state->inHookedDispatcher
		&& (table == gStatUpStringIds || table == gStatDownStringIds)
		&& gBattleCommunication[MULTISTRING_CHOOSER] <= 1 //0 and 1 are the "X's stat rose/fell" strings
		&& state->lastChangeValid
		&& !gNewBS->zMoveData.runningZEffect
		&& state->numEvents < MERGE_MAX_EVENTS;
}

bool8 TryQueueStatMessage(const u16* table)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	struct MessageMergeEvent* event;

	if (!CanQueueStatMessage(table))
	{
		//The caller prints it instead, which reports the change, so a later print can't merge it again
		if (table == gStatUpStringIds || table == gStatDownStringIds)
			state->lastChangeValid = FALSE;
		return FALSE;
	}

	event = &state->events[state->numEvents++];
	event->isAnim = FALSE;
	event->bank = state->lastChangeBank;
	event->statId = state->lastChangeStat;
	event->amount = state->lastChangeAmount;
	state->lastChangeValid = FALSE;
	return TRUE;
}

bool8 TryDeferStatAnim(u8 bank, u16 animArg)
{
	struct MessageMergeState* state;
	struct MessageMergeEvent* event;

	if (!MessageMergeActive())
		return FALSE;

	state = &gNewBS->msgMerge;
	if (state->numEvents >= MERGE_MAX_EVENTS || !state->inHookedDispatcher)
		return FALSE;

	event = &state->events[state->numEvents++];
	event->isAnim = TRUE;
	event->bank = bank;
	event->animArg = animArg;
	return TRUE;
}

//A free battler to print through: not one the animations will use, and not absent
static u8 ChoosePrintBank(u8 busyBanks, u8 preferredBank)
{
	u32 i;

	if (preferredBank < gBattlersCount
	&& !(busyBanks & gBitTable[preferredBank])
	&& !(gAbsentBattlerFlags & gBitTable[preferredBank]))
		return preferredBank;

	for (i = 0; i < gBattlersCount; ++i)
	{
		if (!(busyBanks & gBitTable[i]) && !(gAbsentBattlerFlags & gBitTable[i]))
			return i;
	}

	return NO_BANK;
}

//A unit is what plays at once: its animations run one after another (the battle anim engine
//only runs one at a time) while its messages print. Normally one Pokemon's animation and the
//changes that followed it; consecutive units that are the same change on two Pokemon on the same
//side (Intimidate in doubles) join into one.
static void BeginUnit(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	u8 pos = state->flushPos;
	u8 animBanks = 0;
	u8 printBank;
	u32 i;

	state->numUnitAnims = 0;
	state->nextUnitAnim = 0;
	state->numGroups = 0;
	state->nextGroup = 0;
	state->textStarted = TEXT_NOT_STARTED;

	while (pos < state->numEvents)
	{
		u8 segStart = pos;
		u8 segAnimEnd, segEnd;

		while (pos < state->numEvents && state->events[pos].isAnim)
			++pos;
		segAnimEnd = pos;
		while (pos < state->numEvents && !state->events[pos].isAnim)
			++pos;
		segEnd = pos;

		if (segStart != state->flushPos) //Joining a later segment onto this unit
		{
			struct MessageMergeGroup* group = &state->groups[0];
			bool8 sameChange = segAnimEnd < segEnd;
			u8 bank = sameChange ? state->events[segAnimEnd].bank : 0;
			u8 statMask = 0;

			for (i = segAnimEnd; i < segEnd && sameChange; ++i)
			{
				if (state->events[i].bank != bank || state->events[i].amount != group->amount)
					sameChange = FALSE;
				statMask |= gBitTable[state->events[i].statId];
			}

			if (!sameChange
			|| state->numGroups != 1
			|| group->numBanks != 1
			|| group->banks[0] == bank
			|| SIDE(group->banks[0]) != SIDE(bank)
			|| group->statMask != statMask
			|| (u32) (state->numUnitAnims + segAnimEnd - segStart) > MERGE_MAX_UNIT_ANIMS)
			{
				pos = segStart;
				break;
			}

			group->banks[group->numBanks++] = bank;
		}
		else
		{
			for (i = segAnimEnd; i < segEnd; ++i)
				AddMessageToGroups(state->events[i].bank, state->events[i].statId, state->events[i].amount);
		}

		for (i = segStart; i < segAnimEnd && state->numUnitAnims < MERGE_MAX_UNIT_ANIMS; ++i)
			state->unitAnims[state->numUnitAnims++] = i;
	}

	state->flushPos = pos;
	TryShareStatAnim();
	SplitOversizedGroups();

	for (i = 0; i < state->numUnitAnims; ++i)
		animBanks |= gBitTable[state->events[state->unitAnims[i]].bank];

	printBank = ChoosePrintBank(animBanks, gBankAttacker);
	state->animsAfterText = (printBank == NO_BANK);
	if (printBank == NO_BANK) //Every battler is animating, so print first and animate after
		printBank = ChoosePrintBank(0, gBankAttacker);
	state->printBank = (printBank == NO_BANK) ? 1 : printBank + 1;

	if (state->numGroups == 0)
		state->textStarted = TEXT_DONE;
}

//When both Pokemon on a side got the same change, one animation covers both: the stat animation
//has a vanilla mode (gBattleAnimArgs[3]) that also draws the effect on the battler's partner.
//Nothing in the base game turns it on, so the flag rides in the animation's argument and
//ConsumeSharedStatAnimFlag/InitStatsChangeAnimation turn it on, on both GBAs in a link battle.
static void TryShareStatAnim(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	struct MessageMergeEvent *first, *second;

	if (state->numGroups != 1 || state->groups[0].numBanks != 2 || state->numUnitAnims != 2)
		return;

	first = &state->events[state->unitAnims[0]];
	second = &state->events[state->unitAnims[1]];

	if (second->bank != PARTNER(first->bank)
	|| first->animArg != second->animArg
	|| gBattleMons[first->bank].status2 & STATUS2_SUBSTITUTE
	|| gBattleMons[second->bank].status2 & STATUS2_SUBSTITUTE)
		return;

	state->numUnitAnims = 1;
	first->animArg |= SHARED_STAT_ANIM_FLAG;
}

static void AddMessageToGroups(u8 bank, u8 statId, s8 amount)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	struct MessageMergeGroup* group;
	u32 i;

	for (i = 0; i < state->numGroups; ++i)
	{
		group = &state->groups[i];
		if (group->banks[0] == bank && group->amount == amount)
		{
			group->statMask |= gBitTable[statId];
			return;
		}
	}

	if (state->numGroups >= MERGE_MAX_GROUPS)
		return;

	group = &state->groups[state->numGroups++];
	group->banks[0] = bank;
	group->numBanks = 1;
	group->amount = amount;
	group->statMask = gBitTable[statId];
}

static u8 CountStats(u8 statMask)
{
	u32 i, count = 0;

	for (i = 0; i < ARRAY_COUNT(sStatListOrder); ++i)
	{
		if (statMask & gBitTable[sStatListOrder[i]])
			++count;
	}

	return count;
}

//A group that can't fit in the two-line message window gets split in two, so nothing ever
//needs the player to press A to scroll.
static void SplitOversizedGroups(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	struct MergeToken tokens[MERGE_MAX_TOKENS];
	u32 i, j;

	for (i = 0; i < state->numGroups; ++i)
	{
		struct MessageMergeGroup* group = &state->groups[i];
		struct MessageMergeGroup* newGroup;

		if (FindLineBreak(tokens, TokenizeGroup(group, tokens)) != DOESNT_FIT)
			continue;

		if (state->numGroups >= MERGE_MAX_GROUPS)
			break;

		if (group->numBanks < 2 && CountStats(group->statMask) < 2)
			continue; //Can't be split further

		for (j = state->numGroups; j > i + 1; --j)
			state->groups[j] = state->groups[j - 1];
		++state->numGroups;

		newGroup = &state->groups[i + 1];
		*newGroup = *group;

		if (group->numBanks >= 2)
		{
			group->numBanks = 1;
			newGroup->banks[0] = newGroup->banks[1];
			newGroup->numBanks = 1;
		}
		else
		{
			u8 keep = (CountStats(group->statMask) + 1) / 2;
			u8 firstMask = 0;

			for (j = 0; j < ARRAY_COUNT(sStatListOrder) && keep > 0; ++j)
			{
				if (group->statMask & gBitTable[sStatListOrder[j]])
				{
					firstMask |= gBitTable[sStatListOrder[j]];
					--keep;
				}
			}

			newGroup->statMask = group->statMask & ~firstMask;
			group->statMask = firstMask;
		}

		--i; //Recheck the first half
	}
}

static u8 AddToken(struct MergeToken* tokens, u8 count, u8 kind, u8 bank, const u8* text)
{
	if (count < MERGE_MAX_TOKENS)
	{
		tokens[count].kind = kind;
		tokens[count].bank = bank;
		tokens[count].text = text;
		++count;
	}

	return count;
}

//"Cloyster's Attack, Sp. Atk, and Speed sharply rose!"
static u8 TokenizeGroup(const struct MessageMergeGroup* group, struct MergeToken* tokens)
{
	u32 i, listed, count;
	u8 n = 0;

	n = AddToken(tokens, n, TOKEN_NAME_WITH_PREFIX, group->banks[0], NULL);
	n = AddToken(tokens, n, TOKEN_TEXT, 0, gText_MsgMerge_Possessive);
	if (group->numBanks >= 2)
	{
		n = AddToken(tokens, n, TOKEN_SPACE, 0, NULL);
		n = AddToken(tokens, n, TOKEN_TEXT, 0, gText_MsgMerge_And);
		n = AddToken(tokens, n, TOKEN_SPACE, 0, NULL);
		n = AddToken(tokens, n, TOKEN_NAME, group->banks[1], NULL);
		n = AddToken(tokens, n, TOKEN_TEXT, 0, gText_MsgMerge_Possessive);
	}
	n = AddToken(tokens, n, TOKEN_SPACE, 0, NULL);

	if ((group->statMask & MAIN_STATS_MASK) == MAIN_STATS_MASK && CountStats(group->statMask) == 5)
		n = AddToken(tokens, n, TOKEN_TEXT, 0, gText_MsgMerge_Stats);
	else
	{
		count = CountStats(group->statMask);
		for (i = 0, listed = 0; i < ARRAY_COUNT(sStatListOrder); ++i)
		{
			if (!(group->statMask & gBitTable[sStatListOrder[i]]))
				continue;

			if (listed > 0)
			{
				if (count > 2)
					n = AddToken(tokens, n, TOKEN_TEXT, 0, sText_Comma);
				n = AddToken(tokens, n, TOKEN_SPACE, 0, NULL);
				if (listed == count - 1)
				{
					n = AddToken(tokens, n, TOKEN_TEXT, 0, gText_MsgMerge_And);
					n = AddToken(tokens, n, TOKEN_SPACE, 0, NULL);
				}
			}

			n = AddToken(tokens, n, TOKEN_TEXT, 0, gStatNamesTable[sStatListOrder[i]]);
			++listed;
		}
	}
	n = AddToken(tokens, n, TOKEN_SPACE, 0, NULL);

	if (group->amount >= 3)
		n = AddToken(tokens, n, TOKEN_TEXT, 0, DrasticallyString);
	else if (group->amount == 2)
		n = AddToken(tokens, n, TOKEN_TEXT, 0, BATTLE_STRING(STRINGID_STATSHARPLY));
	else if (group->amount == -2)
		n = AddToken(tokens, n, TOKEN_TEXT, 0, BATTLE_STRING(STRINGID_STATHARSHLY));
	else if (group->amount <= -3)
		n = AddToken(tokens, n, TOKEN_TEXT, 0, SeverelyString);

	return AddToken(tokens, n, TOKEN_TEXT, 0, BATTLE_STRING(group->amount > 0 ? STRINGID_STATROSE : STRINGID_STATFELL));
}

//The nickname shown for a battler, which Illusion can change
static u8 GetShownPartyIndex(u8 bank)
{
	struct Pokemon* party = (SIDE(bank) == B_SIDE_PLAYER) ? gPlayerParty : gEnemyParty;
	return GetIllusionPartyData(bank) - party;
}

//Writes the tokens up to (not including) `end`. For measuring, names are written out with the
//longest prefix, since the other GBA in a link battle may add one this side doesn't.
static u8* RenderTokens(u8* dst, const struct MergeToken* tokens, u8 end, u8 lineBreak, struct NameSlots* slots)
{
	u8 nickname[POKEMON_NAME_LENGTH + 1];
	u32 i, j;

	for (i = 0; i < end; ++i)
	{
		const struct MergeToken* token = &tokens[i];

		switch (token->kind) {
			case TOKEN_TEXT:
				dst = StringCopy(dst, token->text);
				break;
			case TOKEN_SPACE:
				*dst++ = (i == lineBreak) ? CHAR_NEWLINE : CHAR_SPACE;
				*dst = EOS;
				break;
			default: //Names
				if (slots == NULL)
				{
					if (token->kind == TOKEN_NAME_WITH_PREFIX)
						dst = StringCopy(dst, TheOpposingString);
					GetMonData(GetIllusionPartyData(token->bank), MON_DATA_NICKNAME, nickname);
					StringGetEnd10(nickname);
					dst = StringCopy(dst, nickname);
				}
				else
				{
					bool8 withPrefix = (token->kind == TOKEN_NAME_WITH_PREFIX);

					for (j = 0; j < slots->count; ++j)
					{
						if (slots->bank[j] == token->bank && slots->withPrefix[j] == withPrefix)
							break;
					}

					if (j == slots->count)
					{
						if (j >= ARRAY_COUNT(slots->bank))
						{
							slots->overflow = TRUE;
							j = 0;
						}
						else
						{
							slots->bank[j] = token->bank;
							slots->withPrefix[j] = withPrefix;
							++slots->count;
						}
					}

					*dst++ = B_BUFF_PLACEHOLDER_BEGIN;
					*dst++ = sNameSlotPlaceholders[j];
					*dst = EOS;
				}
				break;
		}
	}

	return dst;
}

static u32 MeasureTokens(const struct MergeToken* tokens, u8 start, u8 end)
{
	RenderTokens(gStringVar4, tokens, end, NO_BANK, NULL);
	if (start == 0)
		return GetStringWidth(MERGE_TEXT_FONT, gStringVar4, 0);

	//Width of tokens [start, end): render the head separately and subtract
	{
		u32 total = GetStringWidth(MERGE_TEXT_FONT, gStringVar4, 0);
		RenderTokens(gStringVar4, tokens, start, NO_BANK, NULL);
		return total - GetStringWidth(MERGE_TEXT_FONT, gStringVar4, 0);
	}
}

//The last space token the first line can end at, or DOESNT_FIT if even the first word overflows
static u8 FindLastFittingSpace(const struct MergeToken* tokens, u8 numTokens)
{
	u8 breakAt = DOESNT_FIT;
	u32 i;

	for (i = 0; i < numTokens; ++i)
	{
		if (tokens[i].kind != TOKEN_SPACE)
			continue;
		if (MeasureTokens(tokens, 0, i) > MERGE_LINE_WIDTH)
			break;
		breakAt = i;
	}

	return breakAt;
}

//The space token to break the line at, FITS_ONE_LINE, or DOESNT_FIT
static u8 FindLineBreak(const struct MergeToken* tokens, u8 numTokens)
{
	u8 breakAt;

	if (MeasureTokens(tokens, 0, numTokens) <= MERGE_LINE_WIDTH)
		return FITS_ONE_LINE;

	breakAt = FindLastFittingSpace(tokens, numTokens);
	if (breakAt == DOESNT_FIT || MeasureTokens(tokens, breakAt + 1, numTokens) > MERGE_LINE_WIDTH)
		return DOESNT_FIT;

	return breakAt;
}

static void SetNameSlotBuffer(u8* buffer, u8 bank, bool8 withPrefix)
{
	if (withPrefix)
		PREPARE_MON_NICK_WITH_PREFIX_BUFFER(buffer, bank, GetShownPartyIndex(bank))
	else
		PREPARE_MON_NICK_BUFFER(buffer, bank, GetShownPartyIndex(bank))
}

//Sends the merged text through the unit's print battler as a custom string. The names go in the
//three text buffers, which the print carries along; the real ones are put back after sending.
static void SendMergedText(const struct NameSlots* slots)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	u8* buffers[] = {gBattleTextBuff1, gBattleTextBuff2, gBattleTextBuff3};
	u8 savedBuffers[3][TEXT_BUFF_ARRAY_COUNT];
	const u8* savedLoader = gBattleStringLoader;
	u32 i;

	for (i = 0; i < 3; ++i)
		Memcpy(savedBuffers[i], buffers[i], TEXT_BUFF_ARRAY_COUNT);

	for (i = 0; i < slots->count; ++i)
		SetNameSlotBuffer(buffers[i], slots->bank[i], slots->withPrefix[i]);

	gBattleStringLoader = state->mergedText;
	gActiveBattler = state->printBank - 1;
	EmitPrintString(0, STRINGID_CUSTOMSTRING);
	MarkBufferBankForExecution(gActiveBattler);

	gBattleStringLoader = savedLoader;
	for (i = 0; i < 3; ++i)
		Memcpy(buffers[i], savedBuffers[i], TEXT_BUFF_ARRAY_COUNT);
}

//Two one-line groups share a message (if their names fit in the three text buffers); a group that
//needs two lines gets its own
static bool8 SendNextMergedMessage(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	struct MergeToken tokens[MERGE_MAX_TOKENS], nextTokens[MERGE_MAX_TOKENS];
	struct NameSlots slots = {0};
	u8 numTokens, lineBreak;
	u8* dst = state->mergedText;

	if (state->nextGroup >= state->numGroups)
		return FALSE;

	numTokens = TokenizeGroup(&state->groups[state->nextGroup++], tokens);
	lineBreak = FindLineBreak(tokens, numTokens);
	if (lineBreak == DOESNT_FIT) //Couldn't be split: still wrap, and let the second line run long
		lineBreak = FindLastFittingSpace(tokens, numTokens);
	dst = RenderTokens(dst, tokens, numTokens, lineBreak, &slots);

	if (lineBreak == FITS_ONE_LINE && state->nextGroup < state->numGroups)
	{
		u8 numNextTokens = TokenizeGroup(&state->groups[state->nextGroup], nextTokens);
		struct NameSlots combinedSlots = slots;

		if (FindLineBreak(nextTokens, numNextTokens) == FITS_ONE_LINE)
		{
			RenderTokens(gStringVar4, nextTokens, numNextTokens, NO_BANK, &combinedSlots); //Dry run for the name count
			if (!combinedSlots.overflow)
			{
				*dst++ = CHAR_NEWLINE;
				RenderTokens(dst, nextTokens, numNextTokens, NO_BANK, &slots);
				state->nextGroup++;
			}
		}
	}

	SendMergedText(&slots);
	state->framesSinceTextDone = 0;
	return TRUE;
}

//SplitOversizedGroups stops when the group slots are full. The groups already shown free theirs
//up, so the rest move down and get another split pass before the next send.
static void ReclaimShownGroups(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	u32 i;

	if (state->nextGroup == 0 || state->numGroups < MERGE_MAX_GROUPS)
		return;

	for (i = state->nextGroup; i < state->numGroups; ++i)
		state->groups[i - state->nextGroup] = state->groups[i];
	state->numGroups -= state->nextGroup;
	state->nextGroup = 0;
	SplitOversizedGroups();
}

static bool8 MessageDelayDone(u16 delay)
{
	return gNewBS->msgMerge.framesSinceTextDone >= delay
		#ifdef FLAG_FAST_BATTLE_MESSAGES
		|| FlagGet(FLAG_FAST_BATTLE_MESSAGES)
		#endif
		|| gMain.newKeys & A_BUTTON;
}

static void StepFlush(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	u32 printMask = PrintBankMask();

	//Animating after the text means the print battler may be one of the animating ones, so its
	//busy bits can't be ignored: they may be the previous animation's.
	if (state->nextUnitAnim < state->numUnitAnims
	&& (state->animsAfterText
		? (state->textStarted == TEXT_DONE && gBattleExecBuffer == 0)
		: (gBattleExecBuffer & ~printMask) == 0))
	{
		struct MessageMergeEvent* anim = &state->events[state->unitAnims[state->nextUnitAnim++]];

		gActiveBattler = anim->bank;
		EmitBattleAnimation(0, B_ANIM_STATS_CHANGE, anim->animArg);
		MarkBufferBankForExecution(gActiveBattler);
	}

	switch (state->textStarted) {
		case TEXT_NOT_STARTED:
			if (!(gBattleExecBuffer & printMask))
			{
				state->concurrentText = FALSE;
				SendNextMergedMessage();
				state->textStarted = TEXT_SHOWING;
			}
			break;
		case TEXT_SHOWING:
			if (!(gBattleExecBuffer & printMask) && MessageDelayDone(MERGE_MESSAGE_DELAY))
			{
				ReclaimShownGroups();
				if (!SendNextMergedMessage())
					state->textStarted = TEXT_DONE;
			}
			break;
	}

	if (state->textStarted == TEXT_DONE
	&& state->nextUnitAnim >= state->numUnitAnims
	&& gBattleExecBuffer == 0)
	{
		state->printBank = 0;

		if (state->flushPos < state->numEvents)
			BeginUnit();
		else
		{
			state->numEvents = 0;
			state->flushing = FALSE;
			//A batchable statbuffchange can record its change before the flush starts, and its
			//message still comes after. A held print may be the one reporting the change, though.
			if (state->heldPrintBank != 0)
				state->lastChangeValid = FALSE;
			Memcpy(gBattleTextBuff1, state->savedTextBuffs[0], TEXT_BUFF_ARRAY_COUNT);
			Memcpy(gBattleTextBuff2, state->savedTextBuffs[1], TEXT_BUFF_ARRAY_COUNT);
			Memcpy(gBattleTextBuff3, state->savedTextBuffs[2], TEXT_BUFF_ARRAY_COUNT);
			gBattleStringLoader = state->savedStringLoader;

			if (state->heldPrintBank != 0)
			{
				const u8* savedLoader = gBattleStringLoader;

				gActiveBattler = state->heldPrintBank - 1;
				gBattleStringLoader = state->heldPrintLoader;
				EmitPrintString(0, state->heldPrintStringId);
				MarkBufferBankForExecution(gActiveBattler);
				gBattleStringLoader = savedLoader;
				state->heldPrintBank = 0;
			}

			gActiveBattler = state->savedActiveBattler;
		}
	}
}

//Called from PrepareStringBattle. If a script asked for its next print to run during an animation,
//it goes through the battler picked for that.
u8 TakeConcurrentPrintBank(u8 bank)
{
	struct MessageMergeState* state;

	if (!MessageMergeActive() || gNewBS->msgMerge.concurrentPrintRequest == 0)
		return bank;

	state = &gNewBS->msgMerge;
	bank = state->concurrentPrintRequest - 1;
	state->concurrentPrintRequest = 0;
	state->printBank = bank + 1;
	state->concurrentText = TRUE;
	state->framesSinceTextDone = 0;
	return bank;
}

//Battlers the commands from instr on send to, up to the waitmessage (or, for a skipped one, up to
//the first command that can't run under it). NO_BANK if any of them isn't known to be safe.
//A waitconcurrentprint also ends the window; its battler goes in avoidBanks (if given): the commands
//after it use that battler, so printing through another one keeps them under the message too.
static u8 GetWindowBanks(const u8* instr, bool8 untilPendingWaitEnds, u8* avoidBanks)
{
	u8 banks = 0;
	u32 i;

	if (avoidBanks != NULL)
		*avoidBanks = 0;
	//Without these, the HP commands can hit every spread-move target, print the substitute message,
	//or push Disguise/Ice Face scripts
	bool8 hpTouchesOnlyItsBattler = (gHitMarker & (HITMARKER_IGNORE_SUBSTITUTE | HITMARKER_NON_ATTACK_DMG | HITMARKER_UNABLE_TO_USE_MOVE)) != 0;

	for (i = 0; i < 16; ++i)
	{
		u8 opcode = instr[0];
		u8 length;
		u8 bankArg = NO_BANK;

		if (opcode == 0x28) //goto
		{
			instr = T1_READ_PTR(instr + 1);
			continue;
		}

		if (untilPendingWaitEnds ? !CanRunUnderPendingWait(opcode) : opcode == 0x12)
			return banks;

		switch (opcode) {
			case 0x45: //playanimation
				if (instr[2] == B_ANIM_STATS_CHANGE) //Would be held back for a merged stat message
					return NO_BANK;
				length = 7; bankArg = instr[1]; break;
			case 0x46: length = 10; bankArg = instr[1]; break; //playanimation2
			case 0x0B: //healthbarupdate
			case 0x0C: //datahpupdate
			case 0x5C: //hitanimation
				if (!hpTouchesOnlyItsBattler)
					return NO_BANK;
				length = 2; bankArg = instr[1]; break;
			case 0x98: //updatestatusicon/refreshhpbar
				if (instr[1] == 13) //Every battler
					return NO_BANK;
				length = 2; bankArg = instr[1]; break;
			case 0x64: //statusanimation
				length = 2; bankArg = instr[1]; break;
			case 0x65: length = 6; bankArg = instr[1]; break; //status2animation
			case 0x66: length = 7; bankArg = instr[1]; break; //chosenstatusanimation
			case 0x0E: length = 1; banks |= gBitTable[gBankTarget]; break; //effectivenesssound
			case 0x0A: //waitanimation
			case 0x3A: //waitstate
				length = 1; break;
			case 0x35: //orword
				if ((u32) T1_READ_32(instr + 1) == (u32) &gHitMarker
				&& T1_READ_32(instr + 5) & (HITMARKER_IGNORE_SUBSTITUTE | HITMARKER_NON_ATTACK_DMG))
					hpTouchesOnlyItsBattler = TRUE;
				length = 9; break;
			case 0x36: length = 6; break; //bicbyte
			case 0x37: length = 7; break; //bichalfword
			case 0x38: length = 9; break; //bicword
			case 0xF8: //callasm - only functions known to just set battle variables
				if (((u32) T1_READ_32(instr + 1) & ~1) != ((u32) PrepareLeechSeedHeal & ~1))
					return NO_BANK;
				length = 5; break;
			case 0xFF:
				if (instr[1] == 0x39) //concurrentprintfallback - a no-op once the print overlaps
				{
					length = 4;
					break;
				}
				if (instr[1] == 0x3A && !untilPendingWaitEnds) //waitconcurrentprint
				{
					if (avoidBanks != NULL)
						*avoidBanks = gBitTable[GetBankForBattleScript(instr[2])];
					return banks;
				}
				return NO_BANK;
			default:
				return NO_BANK;
		}

		if (bankArg != NO_BANK)
		{
			if (bankArg == 4) //BS_ATTACKER_WITH_PARTNER
				return NO_BANK;
			banks |= gBitTable[GetBankForBattleScript(bankArg)];
		}

		instr += length;
	}

	return NO_BANK;
}

static bool8 RequestConcurrentPrint(u8 busyBanks, u8 avoidBanks, u8 preferredBank)
{
	u8 printBank;

	//Outside the replaced dispatchers nothing counts down the message's delay, so its waitmessage would never end
	if (busyBanks == NO_BANK || gNewBS->msgMerge.printBank != 0 || !gNewBS->msgMerge.inHookedDispatcher)
		return FALSE;

	printBank = ChoosePrintBank(busyBanks | avoidBanks, preferredBank);
	if (printBank == NO_BANK)
		printBank = ChoosePrintBank(busyBanks, preferredBank); //In singles it can be the only free one
	if (printBank == NO_BANK)
		return FALSE;

	gNewBS->msgMerge.concurrentPrintRequest = printBank + 1;
	return TRUE;
}

static bool8 IsStatusAnimCommand(u8 opcode)
{
	return opcode == 0x64  //statusanimation
		|| opcode == 0x65  //status2animation
		|| opcode == 0x66; //chosenstatusanimation
}

static u8 GetOverlappablePrintLength(const u8* instr)
{
	if (instr[0] == 0x10) //printstring
		return 3;

	if (instr[0] == 0x13) //printfromtable
	{
		const u16* table = (const u16*) T1_READ_PTR(instr + 1);
		if (table != gStatUpStringIds && table != gStatDownStringIds) //Those can trigger Defiant
			return 5;
	}

	return 0;
}

static u8 GetStatusAnimLength(u8 opcode)
{
	switch (opcode) {
		case 0x64: return 2;
		case 0x65: return 6;
		default:   return 7;
	}
}

//Status scripts come in two shapes. Both get their message printing during the animation:
// A) animation, print, waitmessage - "X was burned!" when a status is inflicted. The print runs
//    first, then the animation; the script's own waitmessage waits for the text.
// B) print, waitmessage, animation or hit - "X is paralyzed! It can't move!", "It hurt itself in its
//    confusion!". The print runs, the waitmessage is skipped, and its wait is applied before the first
//    command that isn't part of the animation/HP update that follows.
static bool8 TryOverlapStatusMessage(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	const u8* instr = gBattlescriptCurrInstr;
	u8 printLength;

	if (IsStatusAnimCommand(instr[0]))
	{
		const u8* printInstr = instr + GetStatusAnimLength(instr[0]);

		printLength = GetOverlappablePrintLength(printInstr);
		if (printLength == 0 || printInstr[printLength] != 0x12 //waitmessage
		|| !RequestConcurrentPrint(gBitTable[GetBankForBattleScript(instr[1])], 0, gBankAttacker))
			return FALSE;

		gBattlescriptCurrInstr = printInstr;
		gBattleScriptingCommandsTable[printInstr[0]]();
		state->concurrentPrintRequest = 0; //In case the command printed nothing
		gBattlescriptCurrInstr = instr;
		RunCommandUnderConcurrentPrint();
		if (gBattlescriptCurrInstr == printInstr)
			gBattlescriptCurrInstr = printInstr + printLength;
		return TRUE;
	}

	printLength = GetOverlappablePrintLength(instr);
	if (printLength != 0 && instr[printLength] == 0x12) //waitmessage
	{
		const u8* waitInstr = instr + printLength;
		const u8* next = waitInstr + 3;

		if (!IsStatusAnimCommand(next[0])
		&& next[0] != 0x0E  //effectivenesssound - confusion self-hit
		&& next[0] != 0x5C) //hitanimation
			return FALSE;

		if (!RequestConcurrentPrint(GetWindowBanks(next, TRUE, NULL), 0, gBankAttacker))
			return FALSE;

		gBattleScriptingCommandsTable[instr[0]]();
		state->concurrentPrintRequest = 0;
		state->pendingWait = TRUE;
		state->pendingWaitDelay = T1_READ_16(waitInstr + 1);
		gBattleCommunication[MSG_DISPLAY] = 0;
		gBattlescriptCurrInstr = next;
		return TRUE;
	}

	return FALSE;
}

//What can run under a message whose waitmessage was skipped
static bool8 CanRunUnderPendingWait(u8 opcode)
{
	switch (opcode) {
		case 0x0B: //healthbarupdate
		case 0x0C: //datahpupdate
		case 0x0E: //effectivenesssound
		case 0x35: //orword
		case 0x36: //bicbyte
		case 0x37: //bichalfword
		case 0x38: //bicword
		case 0x3A: //waitstate
		case 0x5C: //hitanimation
		case 0x64: //statusanimation
		case 0x65: //status2animation
		case 0x66: //chosenstatusanimation
		case 0x98: //updatestatusicon
			return TRUE;
	}

	return FALSE;
}

//Called by waitmessage. Returns TRUE once a concurrent message has finished and been shown long enough.
bool8 WaitForConcurrentText(u16 delay)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;

	if ((gBattleExecBuffer & PrintBankMask()) || !MessageDelayDone(delay))
		return FALSE;

	state->concurrentText = FALSE;
	state->printBank = 0;
	return TRUE;
}

//A concurrent print that can't overlap (feature off, tutorial battle, no free battler, unsafe commands
//before the waitmessage) is skipped and runs later, where the script printed before the overlap existed:
//at the next concurrentprintfallback, or else at the waitmessage. That keeps the old order exactly.
static void DeferPrint(const u8* printInstr, bool8 isStringId)
{
	gNewBS->msgMerge.deferredPrint = printInstr;
	gNewBS->msgMerge.deferredPrintIsStringId = isStringId;
}

//Called by waitmessage and concurrentprintfallback. Returns TRUE if it sent a deferred print.
bool8 TryRunDeferredPrint(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	const u8* printInstr = state->deferredPrint;
	const u8* resumeInstr = gBattlescriptCurrInstr;

	if (printInstr == NULL)
		return FALSE;

	state->deferredPrint = NULL;
	if (state->deferredPrintIsStringId)
	{
		PrepareStringBattle(T1_READ_16(printInstr + 1), gBankAttacker);
		gBattleCommunication[MSG_DISPLAY] = 1;
	}
	else
	{
		gBattlescriptCurrInstr = printInstr;
		gBattleScriptingCommandsTable[printInstr[0]]();
		gBattlescriptCurrInstr = resumeInstr;
	}

	return TRUE;
}

//Asks for a print battler for a message followed by the commands from windowStart to its waitmessage
static bool8 RequestPrintBeforeWindow(const u8* windowStart)
{
	u8 busyBanks, avoidBanks;

	if (!MessageMergeActive())
		return FALSE;

	busyBanks = GetWindowBanks(windowStart, FALSE, &avoidBanks);
	return RequestConcurrentPrint(busyBanks, avoidBanks, gBankAttacker);
}

//printstringconcurrent STRING_ID
//Like printstring, but the script keeps running while the message prints, so the animation and
//HP bar that follow play under it. A waitmessage must follow before anything else prints.
void atkFF37_printstringconcurrent(void)
{
	u16 stringId = T1_READ_16(gBattlescriptCurrInstr + 1);

	if (RequestPrintBeforeWindow(gBattlescriptCurrInstr + 3))
	{
		PrepareStringBattle(stringId, gBankAttacker);
		gBattleCommunication[MSG_DISPLAY] = 1;
	}
	else
		DeferPrint(gBattlescriptCurrInstr, TRUE); //Same layout as printstring: the string id follows the opcode

	gBattlescriptCurrInstr += 3;
}

//nextprintconcurrent
//The printstring or printfromtable right after this prints without waiting, so the animation and HP
//bar after it play under the message. A waitmessage must follow before anything else prints.
void atkFF38_nextprintconcurrent(void)
{
	const u8* printInstr = gBattlescriptCurrInstr + 1; //callsecondarytable already stepped past the 0xFF
	u8 printLength = GetOverlappablePrintLength(printInstr);

	if (printLength == 0 //Not a print this can overlap, so it just runs
	|| RequestPrintBeforeWindow(printInstr + printLength))
	{
		gBattlescriptCurrInstr = printInstr;
	}
	else
	{
		DeferPrint(printInstr, FALSE);
		gBattlescriptCurrInstr = printInstr + printLength;
	}
}

//concurrentprintfallback DELAY
//Marks where a concurrent print's message goes when it can't overlap, for scripts that printed it
//before the end of the animation/HP update. There it prints and waits DELAY frames (0 for no wait),
//and the script's own waitmessage then does nothing. A no-op when the print did overlap.
void atkFF39_concurrentprintfallback(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	u16 delay = T1_READ_16(gBattlescriptCurrInstr + 1);

	if (state->fallbackWaiting)
	{
		if (!MessagePauseDone(delay))
		{
			gBattlescriptCurrInstr -= 1; //Back onto the 0xFF so this runs again next frame
			return;
		}

		state->fallbackWaiting = FALSE;
		gBattleCommunication[MSG_DISPLAY] = 0;
	}
	else if (TryRunDeferredPrint())
	{
		if (delay != 0)
		{
			state->fallbackWaiting = TRUE;
			gBattlescriptCurrInstr -= 1;
			return;
		}

		gBattleCommunication[MSG_DISPLAY] = 0;
	}

	gBattlescriptCurrInstr += 3;
}

//waitconcurrentprint BANK
//Ends the stretch a concurrent message prints over early, for when the commands after it need BANK's
//controller: if the message is printing through BANK, waits for it to finish printing. The script's
//waitmessage then gives the reading delay as usual. Otherwise (it printed through another battler,
//or it couldn't overlap) this does nothing and the message keeps printing over what follows, so
//those commands must only use BANK's controller.
void atkFF3A_waitconcurrentprint(void)
{
	struct MessageMergeState* state = &gNewBS->msgMerge;
	u8 bank = GetBankForBattleScript(gBattlescriptCurrInstr[1]);

	if (state->concurrentText && state->printBank == bank + 1)
	{
		//The dispatcher doesn't mask this battler's bits for this command, so it only runs once the text is done.
		//Hand the message back to waitmessage's ordinary delay, which counts from when it's reached.
		state->concurrentText = FALSE;
		state->printBank = 0;
	}

	gBattlescriptCurrInstr += 2;
}

//Called by the AnimTask_StatsChange hook before it reads the argument: strips the shared flag and
//remembers it for InitStatsChangeAnimation, which runs right after
void ConsumeSharedStatAnimFlag(void)
{
	u16* animArg = gBattleAnimArgumentPtr;

	if (*animArg & SHARED_STAT_ANIM_FLAG)
	{
		*animArg &= ~SHARED_STAT_ANIM_FLAG;
		if (gNewBS != NULL)
			gNewBS->msgMerge.sharedStatAnimBank = gBattleAnimAttacker + 1;
	}
}

struct AnimStatsChangeData
{
	u8 battler1;
	u8 battler2;
	u8 hideBattler2;
	s16 data[8]; //gBattleAnimArgs; data[3] also draws the effect on battler2
	u16 species;
};

#define sAnimStatsChangeData (*((struct AnimStatsChangeData**) 0x20399B4))
#define StatsChangeAnimation_Step1 ((TaskFunc) (0x080BB0D8 | 1))

//Replaces the vanilla function at 0x80BB088, adding only the gBattleAnimArgs[3] override.
//The vanilla next step turns it back off if the partner's sprite isn't on screen.
void InitStatsChangeAnimation(u8 taskId)
{
	u32 i;

	if (gNewBS != NULL && gNewBS->msgMerge.sharedStatAnimBank == gBattleAnimAttacker + 1)
	{
		gBattleAnimArgs[3] = TRUE;
		gNewBS->msgMerge.sharedStatAnimBank = 0;
	}

	sAnimStatsChangeData = Calloc(sizeof(struct AnimStatsChangeData));
	for (i = 0; i < ARRAY_COUNT(sAnimStatsChangeData->data); ++i)
		sAnimStatsChangeData->data[i] = gBattleAnimArgs[i];

	gTasks[taskId].func = StatsChangeAnimation_Step1;
}
