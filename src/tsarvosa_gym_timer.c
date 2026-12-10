#include "defines.h"
#include "../include/menu.h"
#include "../include/overworld.h"
#include "../include/script_menu.h"
#include "../include/string_util.h"
#include "../include/task.h"
#include "../include/text.h"
#include "../include/window.h"
#include "../include/constants/flags.h"

#include "../include/new/scripting.h"
#include "../include/new/tsarvosa_gym_timer.h"

/*
tsarvosa_gym_timer.c
	Shows the time left on Iris's question in the top-right corner while her gym challenge is active, and pauses
	the question timer while a menu is open. It's the hardware timer special 0x46 starts: timer 2 overflows once a
	second and timer 3 counts the overflows.

	The box hides while Iris judges an answer. Her script halts the timer for that, and her answer menu is wide
	enough to reach the box, which would leave a hole in the menu when the box was cleared.
*/

#define VAR_CHALLENGE_PROGRESS VAR_MAP_SCENE_TSARVOA_GYM_CHALLENGE_PROGRESS

//What the box last showed, so it only redraws when that changes; 0 when there is no box. A map load clears it,
//along with the windows. The gym's scripts use 0x4000 - 0x4006
#define VAR_TIMER_BOX_SHOWN VAR_TEMP_7
#define BOX_SHOWN_BLINKED_OFF 0x8000

//In seconds, by VAR_CHALLENGE_PROGRESS. Must match the setvar 0x8010 in each GymChallengeNAnswerConfirmation
//in tsarvosa_city.s
static const u8 sQuestionTimeLimits[] = {0, 180, 150, 120, 90, 60, 45, 10};

#define Task_StartMenuDraw          ((TaskFunc) (0x806F168 | 1))
#define Task_StartMenuHandleInput   ((TaskFunc) (0x806F1F0 | 1))
#define Task_ScriptYesNoMenu        ((TaskFunc) (0x809CE54 | 1))

#define BLINK_FRAMES 30
#define TEXT_Y 3 //Same as the start menu's time box

//The field's BG0 tiles end at 0x2FF, where BG2's tilemap starts. The message box and the window frames sit at
//0x198 - 0x21C, and this stays clear of them since it's up while messages show
static const struct WindowTemplate sTimerBoxTemplate __attribute__((aligned(4))) =
{
	.bg = 0,
	.tilemapLeft = 25,
	.tilemapTop = 1,
	.width = 4,
	.height = 2,
	.paletteNum = 15,
	.baseBlock = 0x2F8,
};

//Background, text, shadow, in the field's text palette
static const u8 sNormalTextColours[] = {1, 2, 3};
static const u8 sTimeUpTextColours[] = {1, 4, 5}; //Red

static bool8 IsMenuOpen(void)
{
	return gMain.callback2 != CB2_Overworld
		|| FuncIsActiveTask(Task_StartMenuDraw)
		|| FuncIsActiveTask(Task_StartMenuHandleInput)
		|| FuncIsActiveTask(Task_MultichoiceMenu_HandleInput)
		|| FuncIsActiveTask(Task_ScriptYesNoMenu);
}

static u32 GetSecondsLeft(void)
{
	u32 progress = VarGet(VAR_CHALLENGE_PROGRESS);
	u32 limit = (progress < ARRAY_COUNT(sQuestionTimeLimits)) ? sQuestionTimeLimits[progress] : 0;
	u32 elapsed = sp04A_GetTimerValue();

	//Special 0x4D counts the question as failed once elapsed reaches the limit, which is when this reads 0:00
	return (elapsed >= limit) ? 0 : limit - elapsed;
}

//Windows don't survive leaving the field, so the box is found by its template rather than a saved id
static u8 FindTimerBox(void)
{
	u32 i;

	for (i = 0; i < WINDOWS_MAX; ++i)
	{
		if (GetWindowAttribute(i, WINDOW_TILE_DATA) != 0
		&& GetWindowAttribute(i, WINDOW_BG) == sTimerBoxTemplate.bg
		&& GetWindowAttribute(i, WINDOW_BASE_BLOCK) == sTimerBoxTemplate.baseBlock)
			return i;
	}

	return 0xFF;
}

static void RemoveTimerBox(void)
{
	u8 windowId;

	if (VarGet(VAR_TIMER_BOX_SHOWN) == 0)
		return;

	windowId = FindTimerBox();
	if (windowId != 0xFF)
	{
		ClearStdWindowAndFrameToTransparent(windowId, FALSE);
		CopyWindowToVram(windowId, COPYWIN_MAP);
		RemoveWindow(windowId);
	}

	VarSet(VAR_TIMER_BOX_SHOWN, 0);
}

static void PrintTimeLeft(u8 windowId, u32 secondsLeft)
{
	u8 text[8];
	u8 fg, bg, shadow;
	u8* end;

	end = ConvertIntToDecimalStringN(text, secondsLeft / 60, STR_CONV_MODE_LEFT_ALIGN, 1);
	*end++ = CHAR_COLON;
	ConvertIntToDecimalStringN(end, secondsLeft % 60, STR_CONV_MODE_LEADING_ZEROS, 2);

	//Glyphs draw through one global colour table that a printer only sets when it starts. A message still printing
	//in the field would carry on in these colours
	SaveTextColors(&fg, &bg, &shadow);
	AddTextPrinterParameterized3(windowId, 2, (sTimerBoxTemplate.width * 8 - GetStringWidth(2, text, 0)) / 2, TEXT_Y,
	                             (secondsLeft == 0 && !FlagGet(FLAG_OPTIONS_BLACK_TEXT)) ? sTimeUpTextColours : sNormalTextColours, -1, text);
	RestoreTextColors(&fg, &bg, &shadow);
}

static void DrawTimerBox(void)
{
	u32 secondsLeft = GetSecondsLeft();
	u32 shown = secondsLeft + 1; //Leaves 0 for no box
	u8 windowId = FindTimerBox();
	bool8 newBox = FALSE;

	if (secondsLeft == 0 && (gMain.vblankCounter2 / BLINK_FRAMES) & 1)
		shown |= BOX_SHOWN_BLINKED_OFF;

	if (windowId == 0xFF)
	{
		windowId = AddWindow(&sTimerBoxTemplate);
		if (windowId == 0xFF)
			return; //Window table is full

		DrawStdWindowFrame(windowId, FALSE);
		PutWindowTilemap(windowId);
		newBox = TRUE;
	}
	else if (VarGet(VAR_TIMER_BOX_SHOWN) == shown)
		return;

	FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
	if (!(shown & BOX_SHOWN_BLINKED_OFF))
		PrintTimeLeft(windowId, secondsLeft);

	CopyWindowToVram(windowId, newBox ? COPYWIN_BOTH : COPYWIN_GFX);
	VarSet(VAR_TIMER_BOX_SHOWN, shown);
}

//Called every frame, on every screen, so a menu that leaves the field still pauses the timer
void TsarvosaGymTimer_Update(void)
{
	bool8 counting, menuOpen;

	counting = FlagGet(FLAG_TSARVOSA_GYM_CHALLENGE_ACTIVE) && IsScriptTimerCounting();
	if (!counting && VarGet(VAR_TIMER_BOX_SHOWN) == 0)
		return;

	menuOpen = IsMenuOpen();

	if (counting)
	{
		if (menuOpen && !IsScriptTimerPaused())
			PauseScriptTimer();
		else if (!menuOpen && IsScriptTimerPaused())
			ResumeScriptTimer();
	}

	if (gMain.callback2 != CB2_Overworld)
		return; //Another screen owns the windows

	if (!counting || menuOpen)
		RemoveTimerBox();
	else
		DrawTimerBox();
}

//The start menu draws the same frame it opens, before the next update, and covers this corner
void TsarvosaGymTimer_HideBox(void)
{
	RemoveTimerBox();
}
