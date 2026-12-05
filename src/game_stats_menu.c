#include "defines.h"
#include "../include/bg.h"
#include "../include/field_weather.h"
#include "../include/gpu_regs.h"
#include "../include/list_menu.h"
#include "../include/menu.h"
#include "../include/overworld.h"
#include "../include/palette.h"
#include "../include/scanline_effect.h"
#include "../include/sound.h"
#include "../include/string_util.h"
#include "../include/text.h"
#include "../include/window.h"
#include "../include/constants/game_stat.h"
#include "../include/constants/songs.h"
#include "../include/gba/io_reg.h"

#include "../include/new/dns.h"

/*
game_stats_menu.c
	Full-screen, read-only list of the player's game stats, opened by the Champion Fanatic in Anthra Town.
	Laid out like the Game Modifiers menu (src/game_modifiers_menu.c) without its description pane.

	Adding a stat: add its label to strings/game_stats_menu.string, declare it below and add a row to sGameStatRows.
*/

#define GAME_STATS_FONT 2
#define LIST_VISIBLE_ROWS 9
#define LIST_ROW_HEIGHT 16
#define VALUE_RIGHT_EDGE 222 //Leaves room for the scroll arrows at x 233

enum
{
	STAT_FORMAT_COUNT,
	STAT_FORMAT_PLAY_TIME, //Packed hours << 16 | minutes << 8, like GAME_STAT_FIRST_HOF_PLAY_TIME
};

enum
{
	WIN_TITLE,
	WIN_LIST,
	WINDOW_COUNT,
};

//Same palette slots as the Game Modifiers menu
enum
{
	COLOUR_WHITE = 1,
	COLOUR_DARK_GREY = 2,
	COLOUR_LIGHT_GREY = 3,
	COLOUR_BAND = 11,
	COLOUR_BAND_SHADOW = 12,
	COLOUR_ROW_BG = 13,
	COLOUR_ROW_ALT_BG = 15,
};

struct GameStatRow
{
	const u8* name;
	u8 stat;
	u8 format;
};

struct GameStatsMenu
{
	u8* tilemapPtr;
	u16 scrollArrowPos; //The arrow pair reads the scroll offset through a u16 pointer
	u8 scrollArrowTaskId;
	u8 scrollOffset;
};

#define sGameStatsMenu (*((struct GameStatsMenu**) 0x203E038)) //Shared with gNewBS and the Game Modifiers menu, unused outside battle

extern const u8 gText_GameStatsMenu_Title[];
extern const u8 gText_GameStatsMenu_Hint[];
extern const u8 gText_GameStatsMenu_NotYet[];
extern const u8 gText_GameStatsMenu_TimesSaved[];
extern const u8 gText_GameStatsMenu_StepsTaken[];
extern const u8 gText_GameStatsMenu_PokeChipsFound[];
extern const u8 gText_GameStatsMenu_TotalBattles[];
extern const u8 gText_GameStatsMenu_WildBattles[];
extern const u8 gText_GameStatsMenu_TrainerBattles[];
extern const u8 gText_GameStatsMenu_TutorMovesTaught[];
extern const u8 gText_GameStatsMenu_TimesEnteredHallOfFame[];
extern const u8 gText_GameStatsMenu_PlaytimeAtFirstHoF[];
extern const u8 gText_GameStatsMenu_TimesThePokedexWasChecked[];
extern const u8 gText_GameStatsMenu_PokemonCaught[];
extern const u8 gText_GameStatsMenu_PokemonCaughtToday[];
extern const u8 gText_GameStatsMenu_CriticalCaptures[];
extern const u8 gText_GameStatsMenu_PokemonEvolved[];
extern const u8 gText_GameStatsMenu_FishCaught[];
extern const u8 gText_GameStatsMenu_EXPEarnedToday[];
extern const u8 gText_GameStatsMenu_TradesCompleted[];
extern const u8 gText_GameStatsMenu_ItemsPickedUp[];
extern const u8 gText_GameStatsMenu_HiddenItemsFound[];
extern const u8 gText_GameStatsMenu_TimesTheItemFinderWasUsed[];
extern const u8 gText_GameStatsMenu_ApricornBallsMade[];
extern const u8 gText_GameStatsMenu_PokeballsSwapped[];
extern const u8 gText_GameStatsMenu_PokeChipItemsCrafted[];
extern const u8 gText_GameStatsMenu_PokemonLeftAtTheDaycare[];
extern const u8 gText_GameStatsMenu_EggsHatched[];
extern const u8 gText_GameStatsMenu_TimesHealedAtPokemonCenterOrNurse[];
extern const u8 gText_GameStatsMenu_TimesRestedAtHome[];
extern const u8 gText_GameStatsMenu_TimesEnteredAHotSpring[];
extern const u8 gText_GameStatsMenu_TimesCutWasUsed[];
extern const u8 gText_GameStatsMenu_TimesRockSmashWasUsed[];
extern const u8 gText_GameStatsMenu_TimesSurfWasUsed[];
extern const u8 gText_GameStatsMenu_MealsEaten[];
extern const u8 gText_GameStatsMenu_TrainerHousesCleared[];
extern const u8 gText_GameStatsMenu_TimesTheLuckyDrawWasWon[];
extern const u8 gText_GameStatsMenu_ChangedIVsAndNature[];
extern const u8 gText_GameStatsMenu_RareCandiesUsed[];
extern const u8 gText_GameStatsMenu_JackpotsAtCasino[];
extern const u8 gText_GameStatsMenu_TimesShopped[];
extern const u8 gText_GameStatsMenu_TimesSplashWasUsed[];
extern const u8 gText_GameStatsMenu_TimesStruggleWasUsed[];
extern const u8 gText_GameStatsMenu_LedgesJumpedOffOf[];
extern const u8 gText_GameStatsMenu_TimesThePlayerWasRainedOn[];
extern const u8 gText_GameStatsMenu_TimesMined[];
extern const u8 gText_GameStatsMenu_ItemsFoundWhileMining[];

static const struct GameStatRow sGameStatRows[] =
{
	{.name = gText_GameStatsMenu_TimesSaved,                        .stat = GAME_STAT_SAVED_GAME},
	{.name = gText_GameStatsMenu_StepsTaken,                        .stat = GAME_STAT_STEPS},
	{.name = gText_GameStatsMenu_PokeChipsFound,                    .stat = GAME_STAT_POKECHIPS_FOUND},
	{.name = gText_GameStatsMenu_TotalBattles,                      .stat = GAME_STAT_TOTAL_BATTLES},
	{.name = gText_GameStatsMenu_WildBattles,                       .stat = GAME_STAT_WILD_BATTLES},
	{.name = gText_GameStatsMenu_TrainerBattles,                    .stat = GAME_STAT_TRAINER_BATTLES},
	{.name = gText_GameStatsMenu_TutorMovesTaught,                  .stat = GAME_STAT_TUTOR_MOVES_TAUGHT},
	{.name = gText_GameStatsMenu_TimesEnteredHallOfFame,            .stat = GAME_STAT_ENTERED_HOF},
	{.name = gText_GameStatsMenu_PlaytimeAtFirstHoF,                .stat = GAME_STAT_FIRST_HOF_PLAY_TIME, .format = STAT_FORMAT_PLAY_TIME},
	{.name = gText_GameStatsMenu_TimesThePokedexWasChecked,         .stat = GAME_STAT_CHECKED_POKEDEX},
	{.name = gText_GameStatsMenu_PokemonCaught,                     .stat = GAME_STAT_POKEMON_CAPTURES},
	{.name = gText_GameStatsMenu_PokemonCaughtToday,                .stat = GAME_STAT_CAUGHT_TODAY},
	{.name = gText_GameStatsMenu_CriticalCaptures,                  .stat = GAME_STAT_CRITICAL_CAPTURES},
	{.name = gText_GameStatsMenu_PokemonEvolved,                    .stat = GAME_STAT_EVOLVED_POKEMON},
	{.name = gText_GameStatsMenu_FishCaught,                        .stat = GAME_STAT_FISHING_CAPTURES},
	{.name = gText_GameStatsMenu_EXPEarnedToday,                    .stat = GAME_STAT_EXP_EARNED_TODAY},
	{.name = gText_GameStatsMenu_TradesCompleted,                   .stat = GAME_STAT_POKEMON_TRADES},
	{.name = gText_GameStatsMenu_ItemsPickedUp,                     .stat = GAME_STAT_PICKUP_ITEMS},
	{.name = gText_GameStatsMenu_HiddenItemsFound,                  .stat = GAME_STAT_FOUND_HIDDEN_ITEM},
	{.name = gText_GameStatsMenu_TimesTheItemFinderWasUsed,         .stat = GAME_STAT_USED_ITEMFINDER},
	{.name = gText_GameStatsMenu_ApricornBallsMade,                 .stat = GAME_STAT_APRICORN_BALLS_MADE},
	{.name = gText_GameStatsMenu_PokeballsSwapped,                  .stat = GAME_STAT_POKE_BALLS_SWAPPED},
	{.name = gText_GameStatsMenu_PokeChipItemsCrafted,              .stat = GAME_STAT_POKECHIP_ITEMS_CREATED},
	{.name = gText_GameStatsMenu_PokemonLeftAtTheDaycare,           .stat = GAME_STAT_POKEMON_PUT_IN_DAYCARE},
	{.name = gText_GameStatsMenu_EggsHatched,                       .stat = GAME_STAT_HATCHED_EGGS},
	{.name = gText_GameStatsMenu_TimesHealedAtPokemonCenterOrNurse, .stat = GAME_STAT_USED_POKECENTER_OR_NURSE},
	{.name = gText_GameStatsMenu_TimesRestedAtHome,                 .stat = GAME_STAT_RESTED_AT_HOME},
	{.name = gText_GameStatsMenu_TimesEnteredAHotSpring,            .stat = GAME_STAT_ENTERED_HOT_SPRINGS},
	{.name = gText_GameStatsMenu_TimesCutWasUsed,                   .stat = GAME_STAT_USED_CUT},
	{.name = gText_GameStatsMenu_TimesRockSmashWasUsed,             .stat = GAME_STAT_USED_ROCK_SMASH},
	{.name = gText_GameStatsMenu_TimesSurfWasUsed,                  .stat = GAME_STAT_TIMES_SURF_WAS_USED},
	{.name = gText_GameStatsMenu_MealsEaten,                        .stat = GAME_STAT_MEALS_EATEN},
	{.name = gText_GameStatsMenu_TrainerHousesCleared,              .stat = GAME_STAT_TRAINER_HOUSES_CLEARED},
	{.name = gText_GameStatsMenu_TimesTheLuckyDrawWasWon,           .stat = GAME_STAT_WON_LUCKY_DRAW},
	{.name = gText_GameStatsMenu_ChangedIVsAndNature,               .stat = GAME_STAT_CHANGED_IV_NATURE},
	{.name = gText_GameStatsMenu_RareCandiesUsed,                   .stat = GAME_STAT_RARE_CANDIES_USED},
	{.name = gText_GameStatsMenu_JackpotsAtCasino,                  .stat = GAME_STAT_SLOT_JACKPOTS},
	{.name = gText_GameStatsMenu_TimesShopped,                      .stat = GAME_STAT_SHOPPED},
	{.name = gText_GameStatsMenu_TimesSplashWasUsed,                .stat = GAME_STAT_USED_SPLASH},
	{.name = gText_GameStatsMenu_TimesStruggleWasUsed,              .stat = GAME_STAT_USED_STRUGGLE},
	{.name = gText_GameStatsMenu_LedgesJumpedOffOf,                 .stat = GAME_STAT_JUMPED_DOWN_LEDGES},
	{.name = gText_GameStatsMenu_TimesThePlayerWasRainedOn,         .stat = GAME_STAT_GOT_RAINED_ON},
	{.name = gText_GameStatsMenu_TimesMined,                        .stat = GAME_STAT_TIMES_MINED_UNDERGROUND},
	{.name = gText_GameStatsMenu_ItemsFoundWhileMining,             .stat = GAME_STAT_ITEMS_FOUND_WHILE_MINING},
};

#define GAME_STAT_ROW_COUNT NELEMS(sGameStatRows)
#define MAX_SCROLL_OFFSET ((u8) (GAME_STAT_ROW_COUNT - LIST_VISIBLE_ROWS))

static const struct WindowTemplate sGameStatsMenuWinTemplates[WINDOW_COUNT + 1] __attribute__((aligned(4))) =
{
	[WIN_TITLE] =
	{
		.bg = 0,
		.tilemapLeft = 0,
		.tilemapTop = 0,
		.width = 30,
		.height = 2,
		.paletteNum = 15,
		.baseBlock = 1,
	},
	[WIN_LIST] =
	{
		.bg = 0,
		.tilemapLeft = 0,
		.tilemapTop = 2,
		.width = 30,
		.height = 18,
		.paletteNum = 15,
		.baseBlock = 1 + 30 * 2,
	},
	DUMMY_WIN_TEMPLATE,
};

static const struct BgTemplate sGameStatsMenuBgTemplates[] =
{
	{
		.bg = 0,
		.charBaseIndex = 0,
		.mapBaseIndex = 31,
		.screenSize = 0,
		.paletteMode = 0,
		.priority = 0,
		.baseTile = 0,
	},
};

static const u16 sGameStatsMenuPal[16] =
{
	[0] = RGB(0, 0, 0),
	[COLOUR_WHITE] = RGB(31, 31, 31),
	[COLOUR_DARK_GREY] = RGB(12, 12, 12),
	[COLOUR_LIGHT_GREY] = RGB(25, 25, 24),
	[COLOUR_BAND] = RGB(13, 7, 19),
	[COLOUR_BAND_SHADOW] = RGB(7, 3, 11),
	[COLOUR_ROW_BG] = RGB(31, 31, 31),
	[COLOUR_ROW_ALT_BG] = RGB(29, 28, 30),
};

static const u16 sGameStatsMenuBackdrop = RGB(13, 7, 19);

//Text colour arrays are {background, foreground, shadow}
static const u8 sTitleColour[] = {COLOUR_BAND, COLOUR_WHITE, COLOUR_BAND_SHADOW};

static void Task_GameStatsMenu_HandleInput(u8 taskId);
static void CB2_GameStatsMenu(void);

static void FormatPlayTime(u8* dest, u32 packed)
{
	dest = ConvertIntToDecimalStringN(dest, packed >> 16, STR_CONV_MODE_LEFT_ALIGN, 3);
	*dest++ = CHAR_COLON;
	ConvertIntToDecimalStringN(dest, (packed >> 8) & 0xFF, STR_CONV_MODE_LEADING_ZEROS, 2);
}

static void FormatCount(u8* dest, u32 value)
{
	u8 digits[11];
	u8 length;

	ConvertIntToDecimalStringN(digits, value, STR_CONV_MODE_LEFT_ALIGN, 10);
	length = StringLength(digits);

	for (u32 i = 0; i < length; ++i)
	{
		if (i > 0 && (length - i) % 3 == 0)
			*dest++ = CHAR_COMMA;
		*dest++ = digits[i];
	}

	*dest = EOS;
}

static void PrintTitle(void)
{
	FillWindowPixelBuffer(WIN_TITLE, PIXEL_FILL(COLOUR_BAND));
	AddTextPrinterParameterized4(WIN_TITLE, GAME_STATS_FONT, 6, 1, 0, 0, sTitleColour, -1, gText_GameStatsMenu_Title);
	AddTextPrinterParameterized4(WIN_TITLE, GAME_STATS_FONT, 234 - GetStringWidth(GAME_STATS_FONT, gText_GameStatsMenu_Hint, 0), 1, 0, 0, sTitleColour, -1, gText_GameStatsMenu_Hint);
	CopyWindowToVram(WIN_TITLE, COPYWIN_BOTH);
}

//Draws one visible row into the list window's buffer; the caller copies the window to VRAM
static void DrawListRow(u8 row)
{
	u8 statId = sGameStatsMenu->scrollOffset + row;
	u8 y = row * LIST_ROW_HEIGHT;
	u8 bg = (statId & 1) ? COLOUR_ROW_ALT_BG : COLOUR_ROW_BG; //Stripes are tied to the stat, so they move with a scroll
	u8 colour[] = {bg, COLOUR_DARK_GREY, COLOUR_LIGHT_GREY};
	const struct GameStatRow* entry = &sGameStatRows[statId];
	u32 value = GetGameStat(entry->stat);
	const u8* valueText = gStringVar4;

	FillWindowPixelRect(WIN_LIST, PIXEL_FILL(bg), 0, y, 240, LIST_ROW_HEIGHT);

	if (entry->format == STAT_FORMAT_PLAY_TIME)
	{
		if (GetGameStat(GAME_STAT_ENTERED_HOF) == 0)
			valueText = gText_GameStatsMenu_NotYet;
		else
			FormatPlayTime(gStringVar4, value);
	}
	else
		FormatCount(gStringVar4, value);

	AddTextPrinterParameterized4(WIN_LIST, GAME_STATS_FONT, 6, y + 1, 0, 0, colour, -1, entry->name);
	AddTextPrinterParameterized4(WIN_LIST, GAME_STATS_FONT, VALUE_RIGHT_EDGE - GetStringWidth(GAME_STATS_FONT, valueText, 0), y + 1, 0, 0, colour, -1, valueText);
}

static void PrintList(void)
{
	for (u32 row = 0; row < LIST_VISIBLE_ROWS; ++row)
		DrawListRow(row);

	CopyWindowToVram(WIN_LIST, COPYWIN_BOTH);
}

//Each list row is exactly two tile rows, so a one-row scroll moves whole tiles and only the new row is printed.
//Rendering the full list takes more than a frame, which would swallow quick taps.
static void ScrollOneRow(s8 delta)
{
	u32* pixels = (u32*) GetWindowAttribute(WIN_LIST, WINDOW_TILE_DATA);
	u32 rowWords = (LIST_ROW_HEIGHT / 8) * 30 * TILE_SIZE_4BPP / sizeof(u32);
	u32 keptWords = rowWords * (LIST_VISIBLE_ROWS - 1);

	if (delta > 0) //Content moves up
	{
		for (u32 i = 0; i < keptWords; ++i)
			pixels[i] = pixels[i + rowWords];
		DrawListRow(LIST_VISIBLE_ROWS - 1);
	}
	else
	{
		for (u32 i = keptWords; i-- > 0;)
			pixels[i + rowWords] = pixels[i];
		DrawListRow(0);
	}

	CopyWindowToVram(WIN_LIST, COPYWIN_BOTH);
}

static void CreateScrollArrows(void)
{
	sGameStatsMenu->scrollArrowPos = sGameStatsMenu->scrollOffset;
	sGameStatsMenu->scrollArrowTaskId = AddScrollIndicatorArrowPairParameterized(
		SCROLL_ARROW_UP,
		233, //X
		22, //Top Y
		154, //Bottom Y
		MAX_SCROLL_OFFSET,
		110,
		110,
		&sGameStatsMenu->scrollArrowPos
	);
}

static void Task_GameStatsMenu_FadeIn(u8 taskId)
{
	if (!gPaletteFade->active)
		gTasks[taskId].func = Task_GameStatsMenu_HandleInput;
}

static void Task_GameStatsMenu_FadeOut(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		if (sGameStatsMenu->scrollArrowTaskId != 0xFF)
			RemoveScrollIndicatorArrowPair(sGameStatsMenu->scrollArrowTaskId);

		FreeAllWindowBuffers();
		Free(sGameStatsMenu->tilemapPtr);
		Free(sGameStatsMenu);
		sGameStatsMenu = NULL; //Shared with gNewBS, which battle code reads as "no battle struct" when NULL
		SetMainCallback2(CB2_ReturnToFieldContinueScript);
		DestroyTask(taskId);
	}
}

static void Task_GameStatsMenu_HandleInput(u8 taskId)
{
	struct GameStatsMenu* menu = sGameStatsMenu;
	u16 repeatedKeys = gMain.newAndRepeatedKeys;
	u8 oldOffset = menu->scrollOffset;

	if (repeatedKeys & DPAD_UP)
	{
		if (menu->scrollOffset > 0)
			menu->scrollOffset--;
	}
	else if (repeatedKeys & DPAD_DOWN)
	{
		if (menu->scrollOffset < MAX_SCROLL_OFFSET)
			menu->scrollOffset++;
	}
	else if (repeatedKeys & DPAD_LEFT)
	{
		menu->scrollOffset = (menu->scrollOffset > LIST_VISIBLE_ROWS) ? menu->scrollOffset - LIST_VISIBLE_ROWS : 0;
	}
	else if (repeatedKeys & DPAD_RIGHT)
	{
		menu->scrollOffset = min(menu->scrollOffset + LIST_VISIBLE_ROWS, MAX_SCROLL_OFFSET);
	}
	else if (gMain.newKeys & (A_BUTTON | B_BUTTON))
	{
		PlaySE(SE_SELECT);
		BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
		gTasks[taskId].func = Task_GameStatsMenu_FadeOut;
		return;
	}

	if (menu->scrollOffset == oldOffset)
		return;

	PlaySE(SE_SELECT);
	menu->scrollArrowPos = menu->scrollOffset;

	if (menu->scrollOffset - oldOffset == 1 || oldOffset - menu->scrollOffset == 1)
		ScrollOneRow(menu->scrollOffset - oldOffset);
	else
		PrintList();
}

static void MainCB2_GameStatsMenu(void)
{
	RunTasks();
	AnimateSprites();
	BuildOamBuffer();
	UpdatePaletteFade();
}

static void VBlankCB_GameStatsMenu(void)
{
	LoadOam();
	ProcessSpriteCopyRequests();
	TransferPlttBuffer();
}

static void ClearVramOamPlttRegs(void)
{
	DmaFill16(3, 0, VRAM, VRAM_SIZE);
	DmaFill32(3, 0, OAM, OAM_SIZE);
	DmaFill16(3, 0, PLTT, PLTT_SIZE);
	SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
	SetGpuReg(REG_OFFSET_BG3CNT, 0);
	SetGpuReg(REG_OFFSET_BG2CNT, 0);
	SetGpuReg(REG_OFFSET_BG1CNT, 0);
	SetGpuReg(REG_OFFSET_BG0CNT, 0);
	SetGpuReg(REG_OFFSET_BG3HOFS, 0);
	SetGpuReg(REG_OFFSET_BG3VOFS, 0);
	SetGpuReg(REG_OFFSET_BG2HOFS, 0);
	SetGpuReg(REG_OFFSET_BG2VOFS, 0);
	SetGpuReg(REG_OFFSET_BG1HOFS, 0);
	SetGpuReg(REG_OFFSET_BG1VOFS, 0);
	SetGpuReg(REG_OFFSET_BG0HOFS, 0);
	SetGpuReg(REG_OFFSET_BG0VOFS, 0);
}

static void CB2_GameStatsMenu(void)
{
	switch (gMain.state) {
		case 0:
		default:
			SetVBlankCallback(NULL);
			ClearVramOamPlttRegs();
			gMain.state++;
			break;
		case 1:
			ScanlineEffect_Stop();
			ResetTasks();
			ResetSpriteData();
			ResetTempTileDataBuffers();
			ResetPaletteFade();
			FreeAllSpritePalettes();
			gMain.state++;
			break;
		case 2:
			sGameStatsMenu->tilemapPtr = Calloc(BG_SCREEN_SIZE);
			ResetBgsAndClearDma3BusyFlags(0);
			InitBgsFromTemplates(0, sGameStatsMenuBgTemplates, NELEMS(sGameStatsMenuBgTemplates));
			SetBgTilemapBuffer(0, sGameStatsMenu->tilemapPtr);
			gMain.state++;
			break;
		case 3:
			LoadPalette(&sGameStatsMenuBackdrop, 0, sizeof(sGameStatsMenuBackdrop));
			LoadPalette(sGameStatsMenuPal, 0xF0, sizeof(sGameStatsMenuPal));
			gMain.state++;
			break;
		case 4:
			InitWindows(sGameStatsMenuWinTemplates);
			DeactivateAllTextPrinters();
			for (u32 i = 0; i < WINDOW_COUNT; ++i)
				PutWindowTilemap(i);
			gMain.state++;
			break;
		case 5:
			PrintTitle();
			PrintList();
			CopyBgTilemapBufferToVram(0);
			ShowBg(0);
			gMain.state++;
			break;
		case 6:
			BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
			gMain.state++;
			break;
		case 7:
			SetVBlankCallback(VBlankCB_GameStatsMenu);
			CreateScrollArrows();
			CreateTask(Task_GameStatsMenu_FadeIn, 0);
			SetMainCallback2(MainCB2_GameStatsMenu);
			gMain.state = 0;
			break;
	}
}

static void Task_OpenGameStatsMenu(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		sGameStatsMenu = Calloc(sizeof(struct GameStatsMenu));
		sGameStatsMenu->scrollArrowTaskId = 0xFF;
		PlayRainStoppingSoundEffect();
		gMain.state = 0;
		SetMainCallback2(CB2_GameStatsMenu);
		DestroyTask(taskId);
	}
}

//@Details: Opens the full-screen game stats list. Use with callasm, followed by waitstate.
void OpenGameStatsMenu(void)
{
	FadeScreen(FADE_TO_BLACK, 0);
	CreateTask(Task_OpenGameStatsMenu, 0);
}
