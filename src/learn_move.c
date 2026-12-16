#include "defines.h"
#include "defines_battle.h"
#include "../include/daycare.h"
#include "../include/list_menu.h"
#include "../include/menu.h"
#include "../include/move_reminder.h"
#include "../include/party_menu.h"
#include "../include/string_util.h"
#include "../include/constants/moves.h"
#include "../include/constants/songs.h"
#include "../include/constants/tutors.h"

#include "../include/new/battle_util.h"
#include "../include/new/daycare.h"
#include "../include/new/item.h"
#include "../include/new/learn_move.h"
#include "../include/new/move_reminder_data.h"
#include "../include/new/move_tables.h"
#include "../include/new/util.h"

/*
learn_move.c
	handles functions for pokemon trying to learn moves
*/

extern const u8 gMoveNames[][MOVE_NAME_LENGTH + 1];
extern const u8 PSSIconsTiles[];

#ifdef EXPAND_MOVESETS
	extern const struct LevelUpMove* const gLevelUpLearnsets[];
#else
	#define gLevelUpLearnsets ((struct LevelUpMove**) *((u32*) 0x8043E20)) //extern const struct LevelUpMove* const gLevelUpLearnsets[];
#endif

//#define gMoveToLearn (*((u16*) 0x2024022))
#define sLearningMoveTableID (*((u8*) 0x2024028))
#define sMoveRelearnerStruct ((struct MoveRelearner*) 0x203AAB4)

void GiveBoxMonInitialMoveset(struct BoxPokemon* boxMon)
{
	s32 i, k, index;
	u16 moveStack[MAX_LEARNABLE_MOVES];

	u16 species = GetBoxMonData(boxMon, MON_DATA_SPECIES, NULL);
	s32 level = GetLevelFromBoxMonExp(boxMon);

	for (i = 0, k = 0; !(gLevelUpLearnsets[species][i].level == 0
				  && gLevelUpLearnsets[species][i].level == 0xFF); ++i)
	{
		struct LevelUpMove lvlUpMove = gLevelUpLearnsets[species][i];
		u16 move = lvlUpMove.move;

		#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
		if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER) && !FlagGet(FLAG_BATTLE_FACILITY))
			move = RandomizeMove(move);
		#endif

		if (lvlUpMove.level > level)
			break;

		moveStack[k++] = move;
	}

	index = k - MAX_MON_MOVES;
	if (index < 0)
		index = 0;

	while (index < k && GiveMoveToBoxMon(boxMon, moveStack[index++]) != 0xFFFF);
}

static bool8 IsMultiCandyMoveRangeActive(struct Pokemon* mon)
{
	if (gMultiCandyFromLevel == 0)
		return FALSE;

	// A soft reset mid-flow leaves the range in RAM, and Rare Candies are never used in battle,
	// so a battle level up must clear this if it remains in RAM.
	if (gMain.inBattle || mon != &gPlayerParty[gPartyMenu.slotId] || mon->level != gMultiCandyToLevel)
	{
		gMultiCandyFromLevel = 0;
		return FALSE;
	}

	return TRUE;
}

// Offers every move learned above gMultiCandyFromLevel up to and including mon->level, in learnset order.
// The starting level is excluded because its moves were already offered when the mon reached it.
static u16 MonTryLearningNewMoveInMultiCandyRange(struct Pokemon* mon, bool8 firstMove)
{
	u16 species = mon->species;
	struct LevelUpMove lvlUpMove;

	if (firstMove)
		sLearningMoveTableID = 0;

	for (;; ++sLearningMoveTableID)
	{
		lvlUpMove = gLevelUpLearnsets[species][sLearningMoveTableID];
		if (lvlUpMove.move == 0 && lvlUpMove.level == 0xFF)
		{
			gMultiCandyFromLevel = 0;
			return 0;
		}

		if (lvlUpMove.level > gMultiCandyFromLevel && lvlUpMove.level <= mon->level)
			break;
	}

	gMoveToLearn = lvlUpMove.move;

	#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
	if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER) && !FlagGet(FLAG_BATTLE_FACILITY))
		gMoveToLearn = RandomizeMove(gMoveToLearn);
	#endif

	++sLearningMoveTableID;

	#if (defined SPECIES_ZACIAN_CROWNED && defined SPECIES_ZAMAZENTA_CROWNED)
	if (gMoveToLearn == MOVE_IRONHEAD
	&& ((species == SPECIES_ZACIAN_CROWNED && MoveInMonMoveset(MOVE_BEHEMOTHBLADE, mon))
	 || (species == SPECIES_ZAMAZENTA_CROWNED && MoveInMonMoveset(MOVE_BEHEMOTHBASH, mon))))
		return MON_ALREADY_KNOWS_MOVE;
	#endif

	return GiveMoveToMon(mon, gMoveToLearn);
}

u16 MonTryLearningNewMove(struct Pokemon* mon, bool8 firstMove)
{
	u32 retVal = 0;
	u16 species = mon->species;
	u8 level = mon->level;
	struct LevelUpMove lvlUpMove;

	if (IsMultiCandyMoveRangeActive(mon))
		return MonTryLearningNewMoveInMultiCandyRange(mon, firstMove);

	// since you can learn more than one move per level
	// the game needs to know whether you decided to
	// learn it or keep the old set to avoid asking
	// you to learn the same move over and over again
	if (firstMove)
	{
		sLearningMoveTableID = 0;
		lvlUpMove = gLevelUpLearnsets[species][sLearningMoveTableID];

		while (lvlUpMove.level != level)
		{
			lvlUpMove = gLevelUpLearnsets[species][++sLearningMoveTableID];
			if (lvlUpMove.move == 0
			&&  lvlUpMove.level == 0xFF)
				return 0;
		}
	}

	lvlUpMove = gLevelUpLearnsets[species][sLearningMoveTableID];
	if (lvlUpMove.level == level)
	{
		gMoveToLearn = lvlUpMove.move;

		#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
		if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER) && !FlagGet(FLAG_BATTLE_FACILITY))
			gMoveToLearn = RandomizeMove(gMoveToLearn);
		#endif

		++sLearningMoveTableID;

		#if (defined SPECIES_ZACIAN_CROWNED && defined SPECIES_ZAMAZENTA_CROWNED)
		if (gMoveToLearn == MOVE_IRONHEAD
		&& ((species == SPECIES_ZACIAN_CROWNED && MoveInMonMoveset(MOVE_BEHEMOTHBLADE, mon))
		 || (species == SPECIES_ZAMAZENTA_CROWNED && MoveInMonMoveset(MOVE_BEHEMOTHBASH, mon))))
			return MON_ALREADY_KNOWS_MOVE; //Prevent learning Iron Head again
		#endif

		retVal = GiveMoveToMon(mon, gMoveToLearn);
	}

	return retVal;
}

u16 MonTryLearningNewMoveAfterEvolution(struct Pokemon* mon, bool8 firstMove)
{
	u32 retVal = 0;
	u16 species = mon->species;
	u8 level = mon->level;
	struct LevelUpMove lvlUpMove;

	if (firstMove)
		sLearningMoveTableID = 0;

	lvlUpMove = gLevelUpLearnsets[species][sLearningMoveTableID];
	if (lvlUpMove.move == 0 && lvlUpMove.level == 0xFF) //In case just learned last move and reentered into loop
		return retVal; //0

	while (lvlUpMove.level != 0 && lvlUpMove.level != level)
	{
		lvlUpMove = gLevelUpLearnsets[species][++sLearningMoveTableID];
		if (lvlUpMove.move == 0
		&&  lvlUpMove.level == 0xFF)
			return retVal; //0
	}

	lvlUpMove = gLevelUpLearnsets[species][sLearningMoveTableID];
	if (lvlUpMove.level == level || lvlUpMove.level == 0)
	{
		gMoveToLearn = lvlUpMove.move;

		#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
		if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER) && !FlagGet(FLAG_BATTLE_FACILITY))
			gMoveToLearn = RandomizeMove(gMoveToLearn);
		#endif

		++sLearningMoveTableID;
		retVal = GiveMoveToMon(mon, gMoveToLearn);
	}

	return retVal;
}

u8 GetMoveRelearnerMoves(struct Pokemon* mon, u16* moves)
{
	u16 learnedMoves[4];
	u8 numMoves = 0;
	u16 species = mon->species;
	u8 level = mon->level;
	int i, j, k;

#ifdef FLAG_MOVE_RELEARNER_IGNORE_LEVEL
	if (FlagGet(FLAG_MOVE_RELEARNER_IGNORE_LEVEL))
		level = MAX_LEVEL;
#endif

#ifdef FLAG_EGG_MOVE_RELEARNER
	if (FlagGet(FLAG_EGG_MOVE_RELEARNER))
	{
		numMoves = GetAllEggMoves(mon, moves, TRUE);
		return numMoves;
	}
#endif

	for (i = 0; i < MAX_MON_MOVES; ++i)
		learnedMoves[i] = mon->moves[i];

	for (i = 0; i < MAX_LEARNABLE_MOVES; ++i) //50 max moves can be relearned
	{
		struct LevelUpMove lvlUpMove = gLevelUpLearnsets[species][i];
		u16 move = lvlUpMove.move;

		#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
		if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER))
			move = RandomizeMove(move);
		#endif

		if (move == 0 && lvlUpMove.level == 0xFF)
			break;

		if (lvlUpMove.level <= level)
		{
			for (j = 0; j < MAX_MON_MOVES && learnedMoves[j] != move; ++j)
				;

			if (j == MAX_MON_MOVES)
			{
				for (k = 0; k < numMoves && moves[k] != move; ++k)
					;

				if (k == numMoves)
					moves[numMoves++] = move;
			}
		}
	}

	return numMoves;
}

u8 GetLevelUpMovesBySpecies(u16 species, u16* moves)
{
	u8 numMoves = 0;
	int i;

	for (i = 0; i < MAX_LEARNABLE_MOVES && !(gLevelUpLearnsets[species][i].move == 0
						&& gLevelUpLearnsets[species][i].level == 0xFF); ++i)
	{
		u16 move = gLevelUpLearnsets[species][i].move;

		#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
		if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER) && !FlagGet(FLAG_BATTLE_FACILITY))
			move = RandomizeMove(move);
		#endif

		moves[numMoves++] = move;
	}

	return numMoves;
}

u8 GetLevelUpMovePairsBySpecies(u16 species, struct MovePair* moves)
{
	u8 numMoves = 0;
	int i;

	for (i = 0; i < MAX_LEARNABLE_MOVES && !(gLevelUpLearnsets[species][i].move == 0
						&& gLevelUpLearnsets[species][i].level == 0xFF); ++i)
	{
		u16 move = gLevelUpLearnsets[species][i].move;

		#ifdef FLAG_POKEMON_LEARNSET_RANDOMIZER
		if (FlagGet(FLAG_POKEMON_LEARNSET_RANDOMIZER) && !FlagGet(FLAG_BATTLE_FACILITY))
			move = RandomizeMove(move);
		#endif

		moves[numMoves].move = move;
		moves[numMoves].num = gLevelUpLearnsets[species][i].level;
		++numMoves;
	}

	return numMoves;
}

u8 GetNumberOfRelearnableMoves(struct Pokemon* mon)
{
	u16 moves[MAX_LEARNABLE_MOVES];

	if (GetMonData(mon, MON_DATA_IS_EGG, 0))
		return 0;

	return GetMoveRelearnerMoves(mon, moves); //Returns the number of moves
}

move_t RandomizeMove(u16 move)
{
	if (move == MOVE_NONE)
		return move;

	u16 newMove;
	u32 id = T1_READ_32(gSaveBlock2->playerTrainerId);
	u16 startAt = (id & 0xFFFF) % (u32) NON_Z_MOVE_COUNT;
	u16 xorVal = (id >> 16) % (u32) 0x300; //Only set the bits likely to be in the move
	u32 numAttempts = 0;

	newMove = move + startAt;
	if (newMove >= NON_Z_MOVE_COUNT)
	{
		u16 overflow = newMove - (NON_Z_MOVE_COUNT - 2);
		newMove = overflow;
	}

	newMove ^= xorVal;
	newMove %= (u32) NON_Z_MOVE_COUNT; //Prevent overflow

	while (gSpecialMoveFlags[newMove].gRandomizerBanTable && numAttempts < 100)
	{
		newMove *= xorVal; //Multiply this time
		newMove %= (u32) NON_Z_MOVE_COUNT;
		++numAttempts;
	}

	if (numAttempts >= 100 && gSpecialMoveFlags[newMove].gRandomizerBanTable) //Tried 100 times to change move but can't find a legal one
		newMove = MOVE_TACKLE; //Just replace the move with tackle

	return newMove;
}

u16 BuildLearnableMoveset(struct Pokemon* mon, u16* moves)
{
	u16 numLevelMoves = 0;
	u16 numEggMoves = 0;
	u16 numTotalMoves;
	u16 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
	u16 dexNum = SpeciesToNationalPokedexNum(species);

	numLevelMoves += GetLevelUpMovesBySpecies(species, moves);
	moves += numLevelMoves; //Increase Ptr
	numEggMoves += GetAllEggMoves(mon, moves, FALSE);
	moves += numEggMoves; //Increase Ptr

	numTotalMoves = numLevelMoves + numEggMoves;

	for (int i = 0; i < NUM_TMSHMS; ++i)
	{
		if (CanMonLearnTMHM(mon, i))
		{
			*moves = gTMHMMoves[i];
			++numTotalMoves;
			++moves; //Increase Ptr
		}

		#ifdef EXPANDED_MOVE_TUTORS
		u8 tutRet = CanMonLearnTutorMove(mon, i);
		#else
		u8 tutRet = CanLearnTutorMove(mon->species, i);
		#endif
		if (tutRet == TRUE
		|| (tutRet > TRUE && tutRet == dexNum))
		{
			#ifdef EXPANDED_MOVE_TUTORS
			*moves = GetExpandedTutorMove(i);
			#else
			*moves = GetTutorMove(i);
			#endif

			if (*moves != MOVE_NONE)
			{
				++numTotalMoves;
				++moves; //Increase Ptr
			}
		}
	}

	return numTotalMoves;
}

u16 BuildTMMoveset(struct Pokemon* mon, struct MovePair* moves)
{
	u16 numTotalMoves = 0;

	for (u32 i = 0; i < NUM_TMSHMS; ++i)
	{
		if (CanMonLearnTMHM(mon, i))
		{
			moves[numTotalMoves].num = i + 1;
			moves[numTotalMoves].move = gTMHMMoves[i];
			++numTotalMoves;
		}
	}

	return numTotalMoves;
}

u16 BuildTutorMoveset(struct Pokemon* mon, struct MovePair* moves)
{
	u16 numTotalMoves = 0;
	u16 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
	u16 dexNum = SpeciesToNationalPokedexNum(species);

	for (u32 i = 0; i < NUM_MOVE_TUTORS; ++i)
	{
		#ifdef EXPANDED_MOVE_TUTORS
		u8 tutRet = CanMonLearnTutorMove(mon, i);
		#else
		u8 tutRet = CanLearnTutorMove(mon->species, i);
		#endif
		if (tutRet == TRUE
		|| (tutRet > TRUE && tutRet == dexNum))
		{
			#ifdef EXPANDED_MOVE_TUTORS
			moves->move = GetExpandedTutorMove(i);
			moves->num = i;
			#else
			moves->move = GetTutorMove(i);
			moves->num = i;
			#endif

			if (moves->move != MOVE_NONE)
			{
				++numTotalMoves;
				++moves; //Increase Ptr
			}
		}
	}

	return numTotalMoves;
}

u16 GiveMoveToBoxMon(struct BoxPokemon *boxMon, u16 move)
{
	for (int i = 0; i < MAX_MON_MOVES; i++)
	{
		u16 existingMove = GetBoxMonData(boxMon, MON_DATA_MOVE1 + i, NULL);
		if (!existingMove)
		{
			SetBoxMonData(boxMon, MON_DATA_MOVE1 + i, &move);
			SetBoxMonData(boxMon, MON_DATA_PP1 + i, &gBattleMoves[move].pp);

			if (move == MOVE_SECRETSWORD && GetBoxMonData(boxMon, MON_DATA_SPECIES, NULL) == SPECIES_KELDEO)
			{
				u16 resolute = SPECIES_KELDEO_RESOLUTE;
				SetBoxMonData(boxMon, MON_DATA_SPECIES, &resolute);
			}

			return move;
		}

		if (existingMove == move)
			return -2;
	}

	return 0xFFFF;
}

void SetMonMoveSlot(struct Pokemon* mon, u16 move, u8 slot)
{
	u16 form;

	if (GetMonData(mon, MON_DATA_MOVE1 + slot, NULL) == MOVE_SECRETSWORD
	&& move != MOVE_SECRETSWORD
	&& GetMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_KELDEO_RESOLUTE)
	{
		form = SPECIES_KELDEO; //Keldeo reverts if it forgets Secret Sword
		SetMonData(mon, MON_DATA_SPECIES, &form);
	}

	SetMonData(mon, MON_DATA_MOVE1 + slot, &move);
	SetMonData(mon, MON_DATA_PP1 + slot, &gBattleMoves[move].pp);

	if (move == MOVE_SECRETSWORD && GetMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_KELDEO)
	{
		form = SPECIES_KELDEO_RESOLUTE; //Keldeo transforms if it learns Secret Sword
		SetMonData(mon, MON_DATA_SPECIES, &form);
	}
}

//Move Reminder//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_MOVE_REMINDER_MOVES (MAX_LEARNABLE_MOVES + 1) //50 moves + cancel

struct MoveRelearner
{
    u8 state;
    u8 unk_01;
    u8 unk_02;
    u8 spriteIds[2];
    u8 filler_05[0x13];
    u8 unk_18;
    u8 scrollPositionMaybe;
    u8 numLearnableMoves;
    u8 numToShowAtOnce;
    u8 unk_1C;
    u8 unk_1D;
    u8 unk_1E;
	struct ListMenuItem menuItems[MAX_MOVE_REMINDER_MOVES];	//0x20 - 0x1b8
	u16 moves[MAX_MOVE_REMINDER_MOVES];
	u8 filler[0x41]; //Recycle old string buffer section
	bool8 scheduleMoveInfoUpdate;	// 0x25F, loads new gfx, data if set to 1 (upon scrolling)
	u8 selectedPartyMember;		// 0x260
	u8 selectedMoveSlot;	//0x261
	u8 unk_262;
    u8 listMenuTaskId;
    u8 bg1TilemapBuffer[BG_SCREEN_SIZE]; // 264
    u8 textColor[3]; // A64
	u8 cursorPos; //0xa67
    u8 selectedIndex;
    u16 listMenuScrollPos;
    u16 listMenuScrollRow;
	const u8 listMenuNames[MAX_MOVE_REMINDER_MOVES][MOVE_NAME_LENGTH + 1];
};

#define gMoveRelearnerStruct (*((struct MoveRelearner**) 0x203AAB4))
#define gText_MoveRelearnerAskTeach (u8*) 0x841E3FB


void InitLearnMoveFix(void)
{
	gMoveRelearnerStruct = Calloc(sizeof(struct MoveRelearner));
}


bool8 CheckMoveRelearnerMoveLimit(u8 counter)
{
	return counter < MAX_MOVE_REMINDER_MOVES;
}


u16 GetMoveIdFromRelearnerStruct(u8 index)
{
	return gMoveRelearnerStruct->moves[index];
}


void InitMoveRelearnerMoveIDs(void)
{
	for (u8 i = 0; i < MAX_MOVE_REMINDER_MOVES; ++i)
	{
		gMoveRelearnerStruct->moves[i] = 0;
	}
}


extern const u8 gText_MoveTutorMenu_YourPokemon[];
static u8 BuildMoveTutorMenuMoves(u16* moves);

u8 GetRelearnableMoves(struct Pokemon* mon)
{
	int i = 0;
	u8 numMoves;

	if (gMoveTutorMenuId != 0)
		numMoves = BuildMoveTutorMenuMoves(&gMoveRelearnerStruct->moves[0]);
	else
		numMoves = GetMoveRelearnerMoves(mon, &gMoveRelearnerStruct->moves[0]);
	gMoveRelearnerStruct->numLearnableMoves = numMoves;

	if (numMoves > 0)
	{
		for (i = 0; i < numMoves; ++i)
		{
			StringCopy((void*) &gMoveRelearnerStruct->listMenuNames[i], gMoveNames[gMoveRelearnerStruct->moves[i]]);
			gMoveRelearnerStruct->menuItems[i].name = (const u8*) &gMoveRelearnerStruct->listMenuNames[i];
			gMoveRelearnerStruct->menuItems[i].id = i;
		}
	}

	//Set CANCEL as last option
	StringCopy((void*) &gMoveRelearnerStruct->listMenuNames[i], &gText_Cancel[0]);
	gMoveRelearnerStruct->menuItems[i].id = 0xFE;
	gMoveRelearnerStruct->menuItems[i].name = gText_Cancel;
	gMoveRelearnerStruct->numLearnableMoves++;

	//Buffer nickname; the idle prompt reads "Teach which move to {STR_VAR_1}?"
	if (gMoveTutorMenuId != 0)
		StringCopy(gStringVar1, gText_MoveTutorMenu_YourPokemon);
	else
		GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);

	return gMoveRelearnerStruct->numLearnableMoves;	//total list count
}


const u8* CopyMoveReminderMoveName(u8 cursor)
{
	StringCopy(gStringVar2, gMoveRelearnerStruct->listMenuNames[cursor]);
	//GetMonData(&gPlayerParty[gMoveRelearnerStruct->selectedPartyMember], MON_DATA_NICKNAME, gStringVar3);
	return gText_MoveRelearnerAskTeach;
}


bool16 InitMoveRelearnerWindows(void)
{
	#ifdef EXPAND_MOVE_REMINDER_DESCRIPTION
		return InitWindows(sMoveRelearnerExpandedTemplates);
	#else
		return InitWindows(sMoveRelearnerWindowTemplates);
	#endif
}

void HideMoveReminderBg1Palette(void)
{
	Memset(&gPlttBufferFaded[0], RGB_BLACK, sizeof(u16) * 16);
}

void PrintMoveReminderSplitIcon(u16 move)
{
	BlitBitmapToWindow(2, PSSIconsTiles + 24 * 8 * GetMoveSplitForDisplay(move), 0, 4, 24, 15);
	CopyWindowToVram(0, COPYWIN_GFX); //Moved type icon
}

void PrintTMCaseTypeAndSplitIcons(u16 move, u8 type)
{
	blit_move_info_icon(4, type, 3, 0);
	BlitBitmapToWindow(5, PSSIconsTiles + 24 * 8 * GetMoveSplitForDisplay(move), 1, 0, 24, 15);
	CopyWindowToVram(4, COPYWIN_GFX); //Moved type icon
}

// Hack: Stores TRUE/FALSE in LAST_RESULT, depending on whether the pokemon chosen can learn any moves or not. Fixes weird issues with special 0xDF and other logic that allows a pokemon without egg moves to try learning the Cancel move
void CanLearnAnyMoves()
{
	gSpecialVar_LastResult = GetNumberOfRelearnableMoves(&gPlayerParty[Var8004]) > 0;
}

//The town and Frontier tutors reuse the move relearner screen to show their moves (type, power, accuracy, effect) before the
//player picks a Pokemon. The relearner runs in "browse" mode while gMoveTutorMenuId is set: its list holds the tutor's moves,
//and A/B leave the screen with the choice instead of teaching anything.

void __attribute__((long_call)) Move_Relearner(void);

struct MoveTutorMenu
{
	const u8* tutors;
	u8 count;
	u8 cost; //In Poke Chips
};

static const u8 sMoveTutorMenu_Terrain[] =
{
	TUTOR60_GRASSY_TERRAIN, TUTOR61_MISTY_TERRAIN, TUTOR62_ELECTRIC_TERRAIN, TUTOR63_PSYCHIC_TERRAIN,
};

static const u8 sMoveTutorMenu_Ferrox[] =
{
	TUTOR03_SNORE, TUTOR11_WORRY_SEED, TUTOR12_COVET, TUTOR19_GRAVITY,
	TUTOR21_TELEKINESIS, TUTOR30_ICY_WIND, TUTOR40_GASTRO_ACID, TUTOR16_AFTER_YOU,
};

static const u8 sMoveTutorMenu_Heleo[] =
{
	TUTOR53_GRASS_PLEDGE, TUTOR54_FIRE_PLEDGE, TUTOR55_WATER_PLEDGE, TUTOR06_LOW_KICK,
	TUTOR08_BIND, TUTOR10_BLOCK, TUTOR33_LASER_FOCUS, TUTOR07_UPROAR,
};

static const u8 sMoveTutorMenu_Daimyn[] =
{
	TUTOR00_FIRE_PUNCH, TUTOR01_ICE_PUNCH, TUTOR02_THUNDER_PUNCH, TUTOR04_HEAL_BELL,
	TUTOR09_HELPING_HAND, TUTOR15_SPITE, TUTOR27_PAIN_SPLIT, TUTOR37_MAGIC_ROOM,
};

static const u8 sMoveTutorMenu_Laplaz[] =
{
	TUTOR05_ELECTROWEB, TUTOR14_SNATCH, TUTOR22_MAGNET_RISE, TUTOR23_BOUNCE,
	TUTOR28_TAILWIND, TUTOR29_ENDEAVOR, TUTOR36_MAGIC_COAT, TUTOR38_WONDER_ROOM,
};

static const u8 sMoveTutorMenu_Bruccie[] =
{
	TUTOR13_BUG_BITE, TUTOR20_IRON_DEFENSE, TUTOR24_LAST_RESORT, TUTOR35_DRILL_RUN,
	TUTOR41_FOUL_PLAY, TUTOR42_SUPER_FANG, TUTOR45_THROAT_CHOP, TUTOR49_DUAL_CHOP,
};

static const u8 sMoveTutorMenu_Emraldin[] =
{
	TUTOR56_FRENZY_PLANT, TUTOR57_BLAST_BURN, TUTOR58_HYDRO_CANNON, TUTOR44_SKY_ATTACK,
};

static const u8 sMoveTutorMenu_Tsarvosa[] =
{
	TUTOR17_SYNTHESIS, TUTOR18_SIGNAL_BEAM, TUTOR25_IRON_HEAD, TUTOR26_AQUA_TAIL,
	TUTOR31_ZEN_HEADBUTT, TUTOR34_DRAGON_PULSE, TUTOR46_STOMPING_TANTRUM, TUTOR59_NASTY_PLOT,
};

static const u8 sMoveTutorMenu_Uteya[] =
{
	TUTOR32_SEED_BOMB, TUTOR39_LIQUIDATION, TUTOR43_OUTRAGE, TUTOR47_EARTH_POWER,
	TUTOR48_GUNK_SHOT, TUTOR50_HEAT_WAVE, TUTOR51_HYPER_VOICE, TUTOR52_SUPERPOWER,
};

static const u8 sMoveTutorMenu_Frontier1[] =
{
	TUTOR64_GIGA_DRAIN, TUTOR75_BATON_PASS, TUTOR72_BODY_PRESS, TUTOR88_POWER_SHIFT,
	TUTOR74_POLLEN_PUFF, TUTOR93_SKITTER_SMACK, TUTOR87_CROSS_POISON, TUTOR69_WEATHER_BALL,
};

static const u8 sMoveTutorMenu_Frontier2[] =
{
	TUTOR76_PSYCHIC_FANGS, TUTOR79_FIRE_FANG, TUTOR80_THUNDER_FANG, TUTOR81_ICE_FANG,
	TUTOR83_COSMIC_POWER, TUTOR84_STORED_POWER, TUTOR67_DRAGON_DANCE, TUTOR77_DEFOG,
};

static const u8 sMoveTutorMenu_Frontier3[] =
{
	TUTOR90_DARKEST_LARIAT, TUTOR85_DUAL_WINGBEAT, TUTOR86_BURNING_JEALOUSY, TUTOR71_SCORCHING_SANDS,
	TUTOR70_BRAVE_BIRD, TUTOR65_CLOSE_COMBAT, TUTOR66_AVALANCHE, TUTOR92_AURA_SPHERE,
};

static const u8 sMoveTutorMenu_Frontier4[] =
{
	TUTOR68_GRASSY_GLIDE, TUTOR82_POWER_WHIP, TUTOR73_HURRICANE, TUTOR78_PLAY_ROUGH,
	TUTOR89_POWER_GEM, TUTOR91_MOONBLAST, TUTOR94_POLTERGEIST, TUTOR95_HIGH_HORSEPOWER,
};

#define MOVE_TUTOR_MENU(list, chips) {list, ARRAY_COUNT(list), chips}

//Indexed by the MOVE_TUTOR_MENU_* ids that move_tutors.s passes in var 0x8000
static const struct MoveTutorMenu sMoveTutorMenus[] =
{
	[MOVE_TUTOR_MENU_TERRAIN] = MOVE_TUTOR_MENU(sMoveTutorMenu_Terrain, 5),
	[MOVE_TUTOR_MENU_FERROX] = MOVE_TUTOR_MENU(sMoveTutorMenu_Ferrox, 5),
	[MOVE_TUTOR_MENU_HELEO] = MOVE_TUTOR_MENU(sMoveTutorMenu_Heleo, 5),
	[MOVE_TUTOR_MENU_DAIMYN] = MOVE_TUTOR_MENU(sMoveTutorMenu_Daimyn, 5),
	[MOVE_TUTOR_MENU_LAPLAZ] = MOVE_TUTOR_MENU(sMoveTutorMenu_Laplaz, 5),
	[MOVE_TUTOR_MENU_BRUCCIE] = MOVE_TUTOR_MENU(sMoveTutorMenu_Bruccie, 10),
	[MOVE_TUTOR_MENU_EMRALDIN] = MOVE_TUTOR_MENU(sMoveTutorMenu_Emraldin, 10),
	[MOVE_TUTOR_MENU_TSARVOSA] = MOVE_TUTOR_MENU(sMoveTutorMenu_Tsarvosa, 10),
	[MOVE_TUTOR_MENU_UTEYA] = MOVE_TUTOR_MENU(sMoveTutorMenu_Uteya, 10),
	[MOVE_TUTOR_MENU_FRONTIER_1] = MOVE_TUTOR_MENU(sMoveTutorMenu_Frontier1, 5),
	[MOVE_TUTOR_MENU_FRONTIER_2] = MOVE_TUTOR_MENU(sMoveTutorMenu_Frontier2, 5),
	[MOVE_TUTOR_MENU_FRONTIER_3] = MOVE_TUTOR_MENU(sMoveTutorMenu_Frontier3, 5),
	[MOVE_TUTOR_MENU_FRONTIER_4] = MOVE_TUTOR_MENU(sMoveTutorMenu_Frontier4, 5),
};

static u8 BuildMoveTutorMenuMoves(u16* moves)
{
	const struct MoveTutorMenu* menu = &sMoveTutorMenus[gMoveTutorMenuId - 1];

	for (u32 i = 0; i < menu->count; ++i)
		moves[i] = GetExpandedTutorMove(menu->tutors[i]);

	return menu->count;
}

//callasm with var 0x8000 = MOVE_TUTOR_MENU_* id; follow with waitstate.
//Returns LASTRESULT TRUE with var 0x8005 = tutor id, var 0x8006 = move, var 0x4000 = cost; FALSE if the player backed out.
void MoveTutorMenu_Open(void)
{
	gMoveTutorMenuId = Var8000 + 1;
	Var8004 = 0; //The relearner reads its Pokemon from here; any valid party slot does
	Move_Relearner();
}

//Hooked over the start of the relearner's list input handler; TRUE skips the vanilla handler for this frame.
bool8 MoveTutorMenu_HandleInput(void)
{
	if (gMoveTutorMenuId == 0)
		return FALSE;

	if (!JOY_NEW(A_BUTTON | B_BUTTON))
		return FALSE;

	const struct MoveTutorMenu* menu = &sMoveTutorMenus[gMoveTutorMenuId - 1];
	u8 choice = gMoveRelearnerStruct->cursorPos; //List item id under the cursor; Cancel is 0xFE

	PlaySE(SE_SELECT);

	if (JOY_NEW(A_BUTTON) && choice < menu->count)
	{
		Var8005 = menu->tutors[choice];
		Var8006 = GetExpandedTutorMove(menu->tutors[choice]);
		VarSet(0x4000, menu->cost);
		gSpecialVar_LastResult = TRUE;
	}
	else
		gSpecialVar_LastResult = FALSE;

	gMoveTutorMenuId = 0;
	gMoveRelearnerStruct->state = MENU_STATE_FADE_AND_RETURN;
	return TRUE;
}
