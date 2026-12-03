#include "defines.h"
#include "../include/bg.h"
#include "../include/field_screen_effect.h"
#include "../include/field_weather.h"
#include "../include/gpu_regs.h"
#include "../include/menu.h"
#include "../include/region_map.h"
#include "../include/string_util.h"
#include "../include/text.h"
#include "../include/window.h"
#include "../include/new/dns.h"

/*
 * B2W2-style map name pop-up, ported from Shiny-Miner/Bw-map-pops (itself from pokeemerald-expansion).
 * Replaces the ROM's ShowMapNamePopup / DismissMapNamePopup / IsMapNamePopupTaskActive (see hooks).
 *
 * A bar slides down from the top with the map name while a second bar slides up from the bottom
 * with the clock. The original splits BG0's scroll with an HBlank interrupt on every scanline,
 * which costs enough CPU to slow the overworld down. Instead the bars move in 4px steps: at a
 * multiple of 4, the fine scroll each bar needs is the same (0 or 4) whichever way it moves, so one
 * BG0VOFS plus redrawing the bars' tilemap rows moves both. No interrupts at all.
 */

extern const u8 MapPopupTopTiles[];
extern const u8 MapPopupBottomTiles[];
extern const u16 MapPopupTopPal[];
extern const u8 gText_TimeTuner_Morning[];
extern const u8 gText_TimeTuner_Day[];
extern const u8 gText_TimeTuner_Evening[];
extern const u8 gText_TimeTuner_Night[];
extern const u8 gText_StartMenu_AM[];
extern const u8 gText_StartMenu_PM[];
extern struct Clock gClock;

#define MapNamePopupAppendFloorNum ((u8* (*)(u8* dest, s8 floorNum)) (0x809847C | 1)) //Handles "B1F" and "Rooftop"
#define Task_BattleStart ((TaskFunc) (0x807F620 | 1))
#define gQuestLogState (*(u8*) 0x203ADFA)

#define WINDOW_NONE 0xFF
#define POPUP_PAL_SLOT 13 //Vanilla's pop-up slot, untouched by the DNS and weather tints
#define POPUP_WIDTH 30
#define POPUP_HEIGHT 3
#define POPUP_WINDOW_TILES (POPUP_WIDTH * POPUP_HEIGHT)
#define POPUP_WINDOW_BYTES (POPUP_WINDOW_TILES * TILE_SIZE_4BPP)
#define POPUP_TOP_BASE_BLOCK 0x107
#define POPUP_BOTTOM_BASE_BLOCK (POPUP_TOP_BASE_BLOCK + POPUP_WINDOW_TILES)
#define POPUP_BOTTOM_BAR_Y 136
#define POPUP_OFFSCREEN_Y 24
#define POPUP_SLIDE_STEP 4 //Must stay 4: the shared-scroll trick only holds at multiples of 4
#define POPUP_FRAMES_PER_STEP 2
#define POPUP_PRINT_DELAY 30
#define POPUP_ONSCREEN_TIME 120
#define POPUP_ALPHA BLDALPHA_BLEND(15, 5)
#define POPUP_BLDCNT (BLDCNT_TGT1_BG0 | BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND)
#define TILEMAP_ROWS 32

enum
{
	STATE_SLIDE_IN,
	STATE_WAIT,
	STATE_SLIDE_OUT,
	STATE_PRINT,
};

#define tState         data[0]
#define tTimer         data[1]
#define tYOffset       data[2]
#define tIncomingPopUp data[3]
#define tWindowId      data[4]
#define tWindow2Id     data[5]
#define tDrawn         data[6]
#define tTopRow        data[7]
#define tBottomRow     data[8]
#define tBlendOn       data[9]
#define tSavedBldCnt   data[10]
#define tSavedBldAlpha data[11]
#define tSavedWinIn    data[12]

void Task_MapNamePopUpWindow(u8 taskId);
static void ShowMapNamePopUpWindow(u8 taskId);
static void HideMapNamePopUpWindow(u8 taskId);

static bool8 WeatherUsesBlending(void)
{
	switch (gWeatherPtr->currWeather) {
		case WEATHER_FOG_1:
		case WEATHER_FOG_2:
		case WEATHER_FOG_3:
		case WEATHER_BUBBLES:
			return TRUE;
	}

	return FALSE;
}

//Darken/lighten effects (cave darkness etc.) would be lost if BLDCNT were swapped for alpha blending
static bool8 CanAlphaBlendPopUp(void)
{
	u16 effect = GetGpuReg(REG_OFFSET_BLDCNT) & BLDCNT_EFFECT_DARKEN;
	return !WeatherUsesBlending() && (effect == BLDCNT_EFFECT_NONE || effect == BLDCNT_EFFECT_BLEND);
}

static void RestoreGpuRegIfUnchanged(u8 regOffset, u16 popUpValue, u16 savedValue)
{
	if (GetGpuReg(regOffset) == popUpValue)
		SetGpuReg(regOffset, savedValue);
}

static u8 AddPopUpWindow(u16 baseBlock)
{
	struct WindowTemplate template __attribute__((aligned(4))) =
	{
		.bg = 0,
		.tilemapLeft = 0,
		.tilemapTop = 0, //Unused: the bars' tilemap is drawn by hand as they slide
		.width = POPUP_WIDTH,
		.height = POPUP_HEIGHT,
		.paletteNum = POPUP_PAL_SLOT,
		.baseBlock = baseBlock,
	};

	return AddWindow(&template);
}

static void SetBarRows(u16* tilemap, s16 row, u16 firstTile)
{
	u32 x, y;

	for (y = 0; y < POPUP_HEIGHT; ++y)
	{
		u16* dest = &tilemap[((row + y) & (TILEMAP_ROWS - 1)) * 32];
		for (x = 0; x < POPUP_WIDTH; ++x)
			dest[x] = (firstTile == 0) ? 0 : (firstTile + y * POPUP_WIDTH + x) | (POPUP_PAL_SLOT << 12);
	}
}

static void ClearBars(struct Task* task)
{
	u16* tilemap = GetBgTilemapBuffer(0);

	if (task->tDrawn)
	{
		SetBarRows(tilemap, task->tTopRow, 0);
		SetBarRows(tilemap, task->tBottomRow, 0);
		task->tDrawn = FALSE;
	}
}

//Bars at offset "off" from their resting place: top at screen y -off, bottom at 136 + off
static void PlaceBars(struct Task* task)
{
	u16* tilemap = GetBgTilemapBuffer(0);
	s16 off = task->tYOffset;
	s16 fineScroll = off & 7;

	ClearBars(task);
	task->tTopRow = (fineScroll - off) / 8;
	task->tBottomRow = (POPUP_BOTTOM_BAR_Y + off + fineScroll) / 8;
	SetBarRows(tilemap, task->tTopRow, POPUP_TOP_BASE_BLOCK);
	SetBarRows(tilemap, task->tBottomRow, POPUP_BOTTOM_BASE_BLOCK);
	task->tDrawn = TRUE;

	CopyBgTilemapBufferToVram(0);
	SetGpuReg(REG_OFFSET_BG0VOFS, fineScroll);
}

static const u8* GetTimeOfDayString(void)
{
	if (IsMorning())
		return gText_TimeTuner_Morning;
	if (IsEvening())
		return gText_TimeTuner_Evening;
	if (IsNightTime())
		return gText_TimeTuner_Night;
	return gText_TimeTuner_Day;
}

//Same padlock as the start menu's time box; its colours 1/2 are the bar's black/white here too
static const u8 sTimeTunerLockIcon[32] =
{
	0x11, 0x22, 0x12, 0x11,
	0x21, 0x11, 0x21, 0x11,
	0x21, 0x11, 0x21, 0x11,
	0x22, 0x22, 0x22, 0x12,
	0x22, 0x12, 0x22, 0x12,
	0x22, 0x12, 0x22, 0x12,
	0x22, 0x22, 0x22, 0x12,
	0x11, 0x11, 0x11, 0x11,
};

#define LOCK_ICON_GAP 1
#define LOCK_ICON_WIDTH 8

//"4:28 PM (Day)", or "4:28 PM (<lock>Day)" when tuned. Built locally so it can't clobber
//gStringVars a running script still needs; the padlock goes between the two halves.
static void PrintClock(u8 windowId, const u8* colors)
{
	u8 before[20], after[16];
	u8* dest = before;
	u8 hour = gClock.hour % 12;
	bool8 tuned = IsTimeTuned();
	u32 beforeWidth, x, y = 9;

	dest = ConvertIntToDecimalStringN(dest, (hour == 0) ? 12 : hour, STR_CONV_MODE_LEFT_ALIGN, 2);
	*dest++ = CHAR_COLON;
	dest = ConvertIntToDecimalStringN(dest, gClock.minute, STR_CONV_MODE_LEADING_ZEROS, 2);
	*dest++ = CHAR_SPACE;
	dest = StringCopy(dest, (gClock.hour >= 12) ? gText_StartMenu_PM : gText_StartMenu_AM);
	*dest++ = CHAR_SPACE;
	*dest++ = CHAR_LEFT_PAREN;
	*dest = EOS;

	dest = StringCopy(after, GetTimeOfDayString());
	*dest++ = CHAR_RIGHT_PAREN;
	*dest = EOS;

	beforeWidth = GetStringWidth(2, before, 0);
	x = POPUP_WIDTH * 8 - 8 - beforeWidth - GetStringWidth(2, after, 0);
	if (tuned)
		x -= LOCK_ICON_GAP + LOCK_ICON_WIDTH;

	AddTextPrinterParameterized3(windowId, 2, x, y, colors, 0xFF, before);
	x += beforeWidth;
	if (tuned)
	{
		BlitBitmapToWindow(windowId, sTimeTunerLockIcon, x + LOCK_ICON_GAP, y + 3, 8, 8);
		x += LOCK_ICON_GAP + LOCK_ICON_WIDTH;
	}
	AddTextPrinterParameterized3(windowId, 2, x, y, colors, 0xFF, after);
}

void ShowMapNamePopup_BW(unusedArg bool32 palIntoFadedBuffer)
{
	u8 taskId;
	struct Task* task;

	if (FlagGet(FLAG_HIDE_MAP_NAME_POPUP) || gQuestLogState == 2 || gQuestLogState == 3)
		return;

	taskId = FindTaskIdByFunc(Task_MapNamePopUpWindow);
	if (taskId == 0xFF)
	{
		taskId = CreateTask(Task_MapNamePopUpWindow, 90);
		task = &gTasks[taskId];
		task->tState = STATE_PRINT;
		task->tYOffset = POPUP_OFFSCREEN_Y;
		task->tWindowId = WINDOW_NONE;
		task->tWindow2Id = WINDOW_NONE;
	}
	else
	{
		//Hurry the old pop-up offscreen so the new one can appear (one still waiting to print already reads the new map)
		task = &gTasks[taskId];
		if (task->tState != STATE_PRINT)
		{
			task->tState = STATE_SLIDE_OUT;
			task->tIncomingPopUp = TRUE;
		}
	}
}

//Callers draw on BG0 right after this (messages, menus), so it must be gone immediately like vanilla's
void DismissMapNamePopup_BW(void)
{
	u8 taskId = FindTaskIdByFunc(Task_MapNamePopUpWindow);

	if (taskId != 0xFF)
		HideMapNamePopUpWindow(taskId);
}

bool8 IsMapNamePopupTaskActive_BW(void)
{
	return FuncIsActiveTask(Task_MapNamePopUpWindow);
}

static void RemovePopUpWindowIfOwned(s16* windowId)
{
	//A map reload frees every window; a slot reset to the dummy template no longer belongs to us
	if (*windowId != WINDOW_NONE && gWindows[*windowId].window.bg == 0)
		RemoveWindow(*windowId);
	*windowId = WINDOW_NONE;
}

//The battle transition owns BG0 and the blend registers from here on
static void AbandonPopUp(u8 taskId)
{
	RemovePopUpWindowIfOwned(&gTasks[taskId].tWindowId);
	RemovePopUpWindowIfOwned(&gTasks[taskId].tWindow2Id);
	DestroyTask(taskId);
}

void Task_MapNamePopUpWindow(u8 taskId)
{
	struct Task* task = &gTasks[taskId];

	if (FuncIsActiveTask(Task_BattleStart))
	{
		AbandonPopUp(taskId);
		return;
	}

	switch (task->tState) {
		case STATE_PRINT:
			//The door-exit wipe zeroes WININ until it ends; saving the blend registers mid-wipe
			//and restoring them on dismiss left the overworld black
			if (FuncIsActiveTask(Task_BarnDoorWipe))
				break;

			if (++task->tTimer > POPUP_PRINT_DELAY)
			{
				task->tState = STATE_SLIDE_IN;
				task->tTimer = 0;
				ShowMapNamePopUpWindow(taskId);
				PlaceBars(task);
			}
			break;
		case STATE_SLIDE_IN:
			if (++task->tTimer >= POPUP_FRAMES_PER_STEP)
			{
				task->tTimer = 0;
				task->tYOffset -= POPUP_SLIDE_STEP;
				if (task->tYOffset <= 0)
				{
					task->tYOffset = 0;
					task->tState = STATE_WAIT;
				}
				PlaceBars(task);
			}
			break;
		case STATE_WAIT:
			if (++task->tTimer > POPUP_ONSCREEN_TIME)
			{
				task->tTimer = 0;
				task->tState = STATE_SLIDE_OUT;
			}
			break;
		case STATE_SLIDE_OUT:
			if (++task->tTimer >= POPUP_FRAMES_PER_STEP)
			{
				task->tTimer = 0;
				task->tYOffset += POPUP_SLIDE_STEP;
				if (task->tYOffset >= POPUP_OFFSCREEN_Y)
				{
					task->tYOffset = POPUP_OFFSCREEN_Y;
					if (task->tIncomingPopUp)
					{
						task->tState = STATE_PRINT;
						task->tIncomingPopUp = FALSE;
					}
					else
					{
						HideMapNamePopUpWindow(taskId);
						return;
					}
				}
				PlaceBars(task);
			}
			break;
	}
}

static void HideMapNamePopUpWindow(u8 taskId)
{
	struct Task* task = &gTasks[taskId];

	ClearBars(task);
	CopyBgTilemapBufferToVram(0);

	if (task->tWindowId != WINDOW_NONE)
		RemoveWindow(task->tWindowId);
	if (task->tWindow2Id != WINDOW_NONE)
		RemoveWindow(task->tWindow2Id);

	//A register changed since the pop-up set it belongs to someone else now, and its saved value is stale
	if (task->tBlendOn)
	{
		RestoreGpuRegIfUnchanged(REG_OFFSET_WININ, task->tSavedWinIn | WININ_WIN0_CLR, task->tSavedWinIn);
		RestoreGpuRegIfUnchanged(REG_OFFSET_BLDCNT, POPUP_BLDCNT, task->tSavedBldCnt);
		RestoreGpuRegIfUnchanged(REG_OFFSET_BLDALPHA, POPUP_ALPHA, task->tSavedBldAlpha);
	}

	SetGpuReg(REG_OFFSET_BG0VOFS, 0);
	DestroyTask(taskId);
}

static void ShowMapNamePopUpWindow(u8 taskId)
{
	struct Task* task = &gTasks[taskId];
	u8 text[32];
	static const u8 sTextColors[3] = {0, 2, 3}; //Transparent, white, grey shadow

	if (!task->tBlendOn && CanAlphaBlendPopUp())
	{
		task->tBlendOn = TRUE;
		task->tSavedBldCnt = GetGpuReg(REG_OFFSET_BLDCNT);
		task->tSavedBldAlpha = GetGpuReg(REG_OFFSET_BLDALPHA);
		task->tSavedWinIn = GetGpuReg(REG_OFFSET_WININ);
		SetGpuReg(REG_OFFSET_BLDCNT, POPUP_BLDCNT);
		SetGpuReg(REG_OFFSET_BLDALPHA, POPUP_ALPHA);
		SetGpuReg(REG_OFFSET_WININ, task->tSavedWinIn | WININ_WIN0_CLR);
	}

	if (task->tWindowId == WINDOW_NONE)
		task->tWindowId = AddPopUpWindow(POPUP_TOP_BASE_BLOCK);
	if (task->tWindow2Id == WINDOW_NONE)
		task->tWindow2Id = AddPopUpWindow(POPUP_BOTTOM_BASE_BLOCK);

	//During a fade only the unfaded copy is written; the fade itself produces the faded one
	if (gPaletteFade->active)
		CpuCopy16(MapPopupTopPal, &gPlttBufferUnfaded[POPUP_PAL_SLOT * 16], 32);
	else
		LoadPalette(MapPopupTopPal, POPUP_PAL_SLOT * 16, 32);

	CopyToWindowPixelBuffer(task->tWindowId, MapPopupTopTiles, POPUP_WINDOW_BYTES, 0);
	CopyToWindowPixelBuffer(task->tWindow2Id, MapPopupBottomTiles, POPUP_WINDOW_BYTES, 0);

	MapNamePopupAppendFloorNum(GetMapName(text, gMapHeader.regionMapSectionId, 0), gMapHeader.floorNum);
	AddTextPrinterParameterized3(task->tWindowId, 2, 8, 2, sTextColors, 0xFF, text);

	#ifdef TIME_ENABLED
	PrintClock(task->tWindow2Id, sTextColors);
	#endif

	CopyWindowToVram(task->tWindowId, COPYWIN_GFX);
	CopyWindowToVram(task->tWindow2Id, COPYWIN_GFX);
}
