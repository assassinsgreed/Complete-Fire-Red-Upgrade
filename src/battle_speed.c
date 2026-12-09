#include "defines.h"
#include "defines_battle.h"
#include "../include/main.h"
#include "../include/gba/m4a_internal.h"
#include "../include/m4a.h"
#include "../include/sound.h"
#include "../include/text.h"

#include "../include/new/battle_speed.h"

/*
battle_speed.c
	Replaces the vanilla battle main callback so that the entire per-frame battle step -
	the script engine, the battler controllers, tasks, sprites and text - can be run
	several times per V-Blank, as chosen by the Battle Speed option.

	Music and sound are untouched by this. m4aSoundMain is called from the V-Blank
	interrupt, not from the main loop, so the sound engine still ticks exactly once per
	frame no matter how many times the main callbacks run. That is why the cry and fanfare
	hooks below exist: anything the battle waits on that the sound engine times stays 1x
	unless it is handled separately.

	The same split is behind MPlayImmInitSafe at the bottom of this file. Running
	the main callbacks several times per frame leaves the main loop still executing when the
	V-Blank interrupt fires, where at 1x it would have been idling in the V-Blank wait, so
	interrupts start landing inside main loop code that was written assuming they never do.

	The extra steps are budgeted against the scanline counter. The ROM's WaitForVBlank
	(0x08000890) clears the V-Blank flag before halting, so a frame whose steps run past the
	next V-Blank doesn't finish late, it waits for the V-Blank after that and costs a whole
	frame. Four steps that need 1.1 frames of CPU used to deliver 2x, and two steps that need
	0.55 delivered 1x. Stopping a step short of the budget gives N-1 steps instead.
*/

//Vanilla callback the Poke Dude tutorial hands off to when the player backs out of it
#define CB2_QuitPokeDudeBattle ((MainCallback) (0x080111BC | 1))

//Vanilla sound.c data and statics
#define NUM_FANFARES 14
#define sFanfares ((const struct Fanfare*) 0x083AC990)
#define gMPlay_PokemonCry (*((struct MusicPlayerInfo**) 0x02037ECC))
#define CreateFanfareTask ((void (*)(void)) (0x08071CEC | 1))
extern u16 sFanfareCounter; //BPRE.ld

//Vanilla locks that make VBlankIntr skip its buffered GPU register flush and its DMA queue
#define sGpuRegBufferLocked (*((vu8*) 0x030000C0))
#define sDma3ManagerLocked (*((vu8*) 0x030008C8))

#define LINES_PER_FRAME 228
#define VBLANK_START_LINE 160
#define STEP_BUDGET_MARGIN_LINES 6 //Step-to-step jitter, plus BattleMainCB1, which the first step's measurement doesn't include
#define DEFAULT_OAM_BUILD_LINES 48 //Until the battle has measured a build of its own
#define DEFAULT_STEP_LINES 24 //Until the battle has measured a step of its own

static u8 RunBattleFrame(bool8 buildOam);
static void AdvanceNormalPaletteFade(void);
static void AdvanceHardwarePaletteFade(void);
static u8 GetBattleStepsPerFrame(void);
static u8 LinesSinceVBlankStart(void);
static u8 LinesBetween(u8 start, u8 end);
static bool8 IsLastStepOfFrame(u8 step, u8 steps, u8 line, u8 stepLines, u8 oamLines);
static void OpenBattleSpeedFrame(void);
static void CloseBattleSpeedFrame(void);

/*
	The step budget can't see a step's cost coming: one that clears an anim BG costs more than
	the rest of the frame put together. When one runs a sped-up frame into V-Blank, the frame
	hasn't built its OAM yet, so the hardware would get last frame's sprites with this frame's
	VRAM. Singles show it when a benched Pokemon levels up: the level-up flash moves the active
	battler onto BG2 and hides its sprite, and the DMA that clears BG2 again landed under the
	sprite table where it was still hidden, so the battler vanished for a frame.
	Until the build, VBlankCB_Battle presents nothing and the DMA queue and buffered registers
	wait, so the screen repeats a whole frame instead. Code still running in V-Blank lines
	writes registers directly through SetGpuReg, as it always has.
*/
static void OpenBattleSpeedFrame(void)
{
	if (gNewBS != NULL)
		gNewBS->battleSpeedFrameOpen = TRUE;
}

static void CloseBattleSpeedFrame(void)
{
	if (gNewBS != NULL)
		gNewBS->battleSpeedFrameOpen = FALSE;

	//Both are only ever held inside the call that takes them, and none is running here
	sGpuRegBufferLocked = FALSE;
	sDma3ManagerLocked = FALSE;
}

bool8 BattleSpeedHoldsVBlank(void)
{
	if (gNewBS == NULL || !gNewBS->battleSpeedFrameOpen)
		return FALSE;

	sGpuRegBufferLocked = TRUE;
	sDma3ManagerLocked = TRUE;
	return TRUE;
}

/*
	Normal fades only step once per real frame, because they wait on a flag that V-Blank
	clears. We clear it ourselves so the fade keeps up with the sped-up battle instead of
	playing out in slow motion - it still looks the same, it just finishes in the same amount
	of battle time as everything else. This matters because move animations (e.g. Hyper Beam)
	fade the textbox palette to black and don't wait for it to restore before continuing; at
	1x there's enough time before the action menu needs it, but at higher speeds the menu can
	appear while it's still faded out.

	Hardware fades can't be run through UpdatePaletteFade twice in a frame (see
	AdvanceHardwarePaletteFade), so they get their own advance.
*/
static void AdvanceNormalPaletteFade(void)
{
	if (!gPaletteFade->active || gPaletteFade->mode != NORMAL_FADE)
		return;

	sPlttBufferTransferPending = 0;
	UpdatePaletteFade();
}

/*
	Every move that swaps the battle background (Icicle Crash, Psychic, ...) fades through a
	hardware fade, which only advances once per real frame, so that part of the animation used
	to take the same time at every speed. The extra steps nudge the blend coefficient toward
	its target but stop on it. The step past the target is what finishes the fade, and that
	must stay with the vanilla once-per-frame update: hardwareFadeFinishing is a 1-bit counter,
	and finishing twice before V-Blank samples it flips it back and hangs the fade forever.
*/
static void AdvanceHardwarePaletteFade(void)
{
	if (!gPaletteFade->active || gPaletteFade->mode != HARDWARE_FADE
	|| gPaletteFade->hardwareFadeFinishing || gPaletteFade_delay != 0)
		return;

	if (gPaletteFade->yDec)
	{
		if (gPaletteFade->y > gPaletteFade->targetY)
			--gPaletteFade->y;
	}
	else if (gPaletteFade->y < gPaletteFade->targetY)
		++gPaletteFade->y;
}

/*
	Only the last OAM build before V-Blank is ever shown, so a sped-up frame builds in just one
	step, the one predicted to be its last. Building it there, between AnimateSprites and
	RunTasks as vanilla does, means a sprite a task creates still gets its first animation
	update before it's drawn. Returns the lines the build took, 0 if it didn't build.
*/
static u8 RunBattleFrame(bool8 buildOam)
{
	u8 oamLines = 0;

	AnimateSprites();
	if (buildOam)
	{
		u8 start = LinesSinceVBlankStart();
		u32 vblanks = gMain.vblankCounter2;
		BuildOamBuffer();
		if (gMain.vblankCounter2 == vblanks) //A build that straddled V-Blank wrapped and would under-reserve next frame
			oamLines = LinesBetween(start, LinesSinceVBlankStart());

		if (gNewBS != NULL && gNewBS->battleSpeedFrameOpen)
			CloseBattleSpeedFrame(); //From here on a V-Blank shows this frame's sprites, as it would at 1x
	}
	RunTextPrinters();

	if (gInBattleSpeedExtraPass)
	{
		AdvanceNormalPaletteFade();
		AdvanceHardwarePaletteFade();
	}
	else
		UpdatePaletteFade();

	RunTasks();
	return oamLines;
}

static u8 GetBattleStepsPerFrame(void)
{
	u16 setting;

	//Both consoles advance one battle step per V-Blank, so extra steps desync the link
	if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_LINK_ESTABLISHED))
		return 1;

	//The scripted tutorials pace their voiceover frames against the text engine
	if (gBattleTypeFlags & (BATTLE_TYPE_OAK_TUTORIAL | BATTLE_TYPE_OLD_MAN | BATTLE_TYPE_POKE_DUDE))
		return 1;

	setting = VarGet(VAR_BATTLE_SPEED);
	if (setting >= OPTIONS_BATTLE_SPEED_COUNT)
		setting = OPTIONS_BATTLE_SPEED_NORMAL;

	return setting + 1;
}

/*
	Measured from the V-Blank the main loop woke on. If a step overruns into the next V-Blank
	this wraps back to near zero, which is still right: that V-Blank is already lost, and the
	frame now has until the following one.
*/
static u8 LinesSinceVBlankStart(void)
{
	return (REG_VCOUNT + LINES_PER_FRAME - VBLANK_START_LINE) % LINES_PER_FRAME;
}

static u8 LinesBetween(u8 start, u8 end)
{
	return (end + LINES_PER_FRAME - start) % LINES_PER_FRAME;
}

//Whether no further step will fit after this one, so this one should build OAM
static bool8 IsLastStepOfFrame(u8 step, u8 steps, u8 line, u8 stepLines, u8 oamLines)
{
	return step + 1 >= steps
		|| line + 2 * stepLines + oamLines + STEP_BUDGET_MARGIN_LINES >= LINES_PER_FRAME;
}

bool8 IsBattleSpedUp(void)
{
	return gMain.callback2 == BattleMainCB2 && GetBattleStepsPerFrame() > 1;
}

/*
	Hooked over the vanilla IsCryPlaying (0x08072214), whose only ROM callers are the move
	animation sound tasks. A cry only starts at V-Blank, so an extra pass in the frame a cry
	was queued always reads "not playing". The two-part cries (Growl, Roar, echoes) would then
	start their second half on top of the first, so extra passes answer TRUE and only a
	frame's first pass, which has had a V-Blank since, is believed.
*/
bool8 IsCryPlaying_BattleSpeed(void)
{
	if (gInBattleSpeedExtraPass)
		return TRUE;

	return IsPokemonCryPlaying(gMPlay_PokemonCry);
}

//Hooked over the vanilla SoundTask_WaitForCry (0x080DD2F4), the move animations' "wait for the cry to end"
void SoundTask_WaitForCry_BattleSpeed(u8 taskId)
{
	if (IsBattleSpedUp())
	{
		DestroyAnimVisualTask(taskId); //The cry rings out under the rest of the animation
		return;
	}

	if (gTasks[taskId].data[9] < 2)
		++gTasks[taskId].data[9]; //The cry hasn't reached V-Blank yet
	else if (!IsCryPlaying())
		DestroyAnimVisualTask(taskId);
}

/*
	Hooked over the vanilla function (0x080721F0). A sped-up battle doesn't wait for cries: it
	answers "finished" straight away but leaves the cry songs alone, so the cry still plays
	at its normal pitch and length underneath the battle. The vanilla clear would cut it off.

	This also covers the V-Blank race. A cry only starts during V-Blank, so in the frame it's
	queued it reads as not playing, and the vanilla clear threw it away before it sounded.
	That race needs extra passes, and extra passes only happen when the battle is sped up.
*/
bool8 IsCryPlayingOrClearCrySongs_BattleSpeed(void)
{
	if (IsBattleSpedUp())
		return FALSE;

	if (IsPokemonCryPlaying(gMPlay_PokemonCry))
		return TRUE;

	ClearPokemonCrySongs();
	return FALSE;
}

/*
	Hooked over the vanilla StopCryAndClearCrySongs (0x080721C4). Its only battle caller is the
	double-battle send-out cry task (0x0804B174, 0x0804B202), which stops the first Pokemon's cry
	once IsCryPlayingOrClearCrySongs says it's over, then plays the second. Sped up, that answer
	comes straight away, so the stop would cut the first cry off: let the two overlap instead,
	like every other cry the sped-up battle no longer waits for.
*/
void StopCryAndClearCrySongs_BattleSpeed(void)
{
	if (IsBattleSpedUp())
		return;

	m4aMPlayStop(gMPlay_PokemonCry);
	ClearPokemonCrySongs();
}

/*
	Hooked over the vanilla PlayFanfare (0x08071C60). The fanfare's length is a frame counter
	in Task_Fanfare, which a sped-up battle already steps N times per frame, so the battle music
	came back while the fanfare was still playing. Raising the fanfare's tempo by the same
	factor makes it end with the counter. MPlayStart resets the tempo, so the next song on that
	player is unaffected.
*/
void PlayFanfare_BattleSpeed(u16 songNum)
{
	u32 i;

	for (i = 0; i < NUM_FANFARES; ++i)
	{
		if (sFanfares[i].songNum == songNum)
			break;
	}

	PlayFanfareByFanfareNum(i < NUM_FANFARES ? i : 0);
	CreateFanfareTask();

	if (i < NUM_FANFARES && IsBattleSpedUp())
	{
		struct MusicPlayerInfo* player = gMPlayTable[gSongTable[songNum].ms].info;

		if (player->songHeader == gSongTable[songNum].header) //Not refused or skipped, so the tempo can't land on whatever was playing
			m4aMPlayTempoControl(player, 0x100 * GetBattleStepsPerFrame());
	}
}

static bool8 IsFanfarePlayerSilent(void)
{
	u32 i;
	struct MusicPlayerInfo* player = gMPlayTable[gSongTable[sFanfares[0].songNum].ms].info; //Every fanfare shares one player

	for (i = 0; i < player->trackCount; ++i)
	{
		if (player->tracks[i].flags & MPT_FLG_EXIST) //Set by MPlayStart itself, so a fanfare started this frame already reads as playing
			return FALSE;
	}

	return TRUE;
}

/*
	Hooked over the vanilla Task_Fanfare (0x08071CBC). The fanfare plays at the speed chosen, but
	its counter only runs as often as the battle actually steps, and the step budget can deliver
	fewer. Rather than sit in silence until the counter catches up, end the wait once the music
	has finished.
*/
void Task_Fanfare_BattleSpeed(u8 taskId)
{
	if (sFanfareCounter != 0 && IsBattleSpedUp() && IsFanfarePlayerSilent())
		sFanfareCounter = 0;

	if (sFanfareCounter != 0)
	{
		--sFanfareCounter;
		return;
	}

	m4aMPlayContinue(&gMPlayInfo_BGM);
	DestroyTask(taskId);
}

void NewBattleMainCB2(void)
{
	u8 i, steps, stepStart, stepCost, maxStepCost, oamLines, builtOamLines;
	bool8 lastStep;
	u32 vblanks;

	steps = GetBattleStepsPerFrame();

	if (steps <= 1)
	{
		RunBattleFrame(TRUE);
	}
	else
	{
		u16 newKeys = gMain.newKeys;
		u16 newKeysRaw = gMain.newKeysRaw;
		u16 newAndRepeatedKeys = gMain.newAndRepeatedKeys;

		//Last frame's measurements: the frame's one OAM build is held back from every step's budget, and the step cost predicts the first step
		oamLines = (gNewBS != NULL && gNewBS->battleSpeedOamLines != 0) ? gNewBS->battleSpeedOamLines : DEFAULT_OAM_BUILD_LINES;
		maxStepCost = (gNewBS != NULL && gNewBS->battleSpeedStepLines != 0) ? gNewBS->battleSpeedStepLines : DEFAULT_STEP_LINES;

		stepStart = LinesSinceVBlankStart();
		vblanks = gMain.vblankCounter2;
		lastStep = IsLastStepOfFrame(0, steps, stepStart, maxStepCost, oamLines);
		OpenBattleSpeedFrame();
		builtOamLines = RunBattleFrame(lastStep);
		maxStepCost = LinesBetween(stepStart, LinesSinceVBlankStart()) - builtOamLines;
		if (gMain.vblankCounter2 != vblanks)
			maxStepCost = LINES_PER_FRAME; //The step ran past a V-Blank, so its cost wrapped and reads short

		//ReadKeys only runs once per V-Blank, so without this every extra step sees the same press and triggers it again
		gMain.newKeys = 0;
		gMain.newKeysRaw = 0;
		gMain.newAndRepeatedKeys = 0;
		gInBattleSpeedExtraPass = TRUE;

		for (i = 1; i < steps && !lastStep; ++i)
		{
			if (gMain.callback2 != BattleMainCB2)
				break; //The battle handed the screen off mid-step, so stop stepping it

			stepStart = LinesSinceVBlankStart();
			if (stepStart + maxStepCost + oamLines + STEP_BUDGET_MARGIN_LINES >= LINES_PER_FRAME)
				break; //Another step would miss V-Blank, and a missed V-Blank costs a whole frame

			vblanks = gMain.vblankCounter2;
			lastStep = IsLastStepOfFrame(i, steps, stepStart, maxStepCost, oamLines);
			BattleMainCB1(); //gBattleMainFunc + every gBattlerControllerFuncs entry

			if (gMain.callback2 != BattleMainCB2)
			{
				lastStep = FALSE; //Didn't build
				break; //Opening the bag or party menu frees the battle's windows, so RunTextPrinters would render into freed memory
			}

			builtOamLines = RunBattleFrame(lastStep);

			stepCost = LinesBetween(stepStart, LinesSinceVBlankStart()) - builtOamLines;
			if (gMain.vblankCounter2 != vblanks)
				stepCost = LINES_PER_FRAME;
			if (stepCost > maxStepCost)
				maxStepCost = stepCost;
		}

		//The budget stopped short of the predicted last step, so build here. Skipped after a handoff: the new screen owns OAM now
		if (!lastStep && gMain.callback2 == BattleMainCB2)
		{
			stepStart = LinesSinceVBlankStart();
			vblanks = gMain.vblankCounter2;
			BuildOamBuffer();
			if (gMain.vblankCounter2 == vblanks)
				builtOamLines = LinesBetween(stepStart, LinesSinceVBlankStart());
		}

		CloseBattleSpeedFrame(); //Also after a handoff or a mid-frame free of gNewBS, so a held V-Blank never leaves its locks behind

		if (gNewBS != NULL)
		{
			if (builtOamLines != 0)
				gNewBS->battleSpeedOamLines = builtOamLines;
			gNewBS->battleSpeedStepLines = maxStepCost;
		}

		gInBattleSpeedExtraPass = FALSE;
		gMain.newKeys = newKeys;
		gMain.newKeysRaw = newKeysRaw;
		gMain.newAndRepeatedKeys = newAndRepeatedKeys;
	}

	if (JOY_HELD(B_BUTTON) && gBattleTypeFlags & BATTLE_TYPE_POKE_DUDE)
	{
		gBattleOutcome = B_OUTCOME_DREW;
		Var800D = 3;
		ResetPaletteFadeControl();
		BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 0x10, RGB_BLACK);
		SetMainCallback2(CB2_QuitPokeDudeBattle);
	}
}

// There's a very rare chance that certain battle actions like mega evolution will result in
// a constant ringing sound when used which remains after battle. This code replaces the vanilla  sound effect
// loop with one that handles sound effect locks better. 
#define TRACK_WIPE_WORDS (64 / sizeof(u32)) // Vanilla clears exactly 64 bytes, leaving cmdPtr at 0x40 intact

void MPlayImmInitSafe(struct MusicPlayerInfo* mplayInfo)
{
	s32 trackCount;
	struct MusicPlayerTrack* track;
	volatile u32* ident = (volatile u32*) &mplayInfo->ident;

	if (*ident != ID_NUMBER)
		return; // Another m4a routine already owns this player

	*ident = ID_NUMBER + 1; // Locks MPlayMain out until the tracks are consistent again
	asm volatile ("" ::: "memory"); // The lock is worthless if the compiler sinks this store past the wipe below

	trackCount = mplayInfo->trackCount;
	track = mplayInfo->tracks;

	while (trackCount > 0)
	{
		if ((track->flags & MPT_FLG_EXIST) && (track->flags & MPT_FLG_START))
		{
			u32 i;
			u32* wipe = (u32*) track;

			for (i = 0; i < TRACK_WIPE_WORDS; ++i)
				wipe[i] = 0;

			track->flags = MPT_FLG_EXIST;
			track->bendRange = 2;
			track->volX = 64;
			track->lfoSpeed = 22;
			track->tone.type = 1;
		}

		--trackCount;
		++track;
	}

	asm volatile ("" ::: "memory");
	*ident = ID_NUMBER;
}
