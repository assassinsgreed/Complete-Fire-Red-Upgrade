#include "defines.h"
#include "../include/bg.h"
#include "../include/event_data.h"
#include "../include/field_weather.h"
#include "../include/gpu_regs.h"
#include "../include/main.h"
#include "../include/menu.h"
#include "../include/overworld.h"
#include "../include/palette.h"
#include "../include/pokemon_icon.h"
#include "../include/pokemon_summary_screen.h"
#include "../include/scanline_effect.h"
#include "../include/sound.h"
#include "../include/string_util.h"
#include "../include/text.h"
#include "../include/window.h"
#include "../include/constants/songs.h"
#include "../include/gba/io_reg.h"

#include "../include/new/build_pokemon.h"
#include "../include/new/dns.h"
#include "../include/new/frontier.h"
#include "../include/new/util.h"

/*
battle_maze_screen.c
	The Battle Maze's fork screen: the team the player was just dealt across the top, the paths
	ahead as three cards, and the highlighted path's clue and boons underneath. R opens the
	summary screen on the team, which is the only way to see their moves before choosing.

	Two layers: BG1 is a drifting diagonal-line maze pattern built from two generated tiles, and BG0
	holds the windows. Window pixels left at colour 0 are transparent, so the panels are drawn as
	rounded boxes and the maze shows through the gaps between them.

	Open with callasm OpenMazeForkScreen + waitstate, after FrontierChallenge_RollMazeForks.
	The pick is written to gMazeState.chosen; B never leaves without one.
*/

enum
{
	WIN_HEADER,
	WIN_TEAM,
	WIN_CARDS,
	WIN_DETAIL,
	WIN_FOOTER,
	WIN_INFO, // The L popup. Covers the cards, detail panel and footer, so only one set of tilemaps is down at a time.
	WINDOW_COUNT,
};

// Palette 15, shared by every window. 0 is transparent and lets the maze through.
// 1-3 keep the vanilla text palette's roles (white, dark, light grey): the button glyphs in the footer
// are drawn with those slots directly, not with the printer's colours.
enum
{
	COLOUR_TEXT = 1,
	COLOUR_PANEL_EDGE,
	COLOUR_TEXT_DIM,
	COLOUR_PANEL,
	COLOUR_TEXT_SHADOW,
	COLOUR_SAFE,
	COLOUR_SAFE_DEEP,
	COLOUR_RISKY,
	COLOUR_RISKY_DEEP,
	COLOUR_DARK,
	COLOUR_DARK_DEEP,
	COLOUR_GOLD,
	COLOUR_LABEL,
	COLOUR_BAND,
	COLOUR_BAND_EDGE,
};

enum
{
	SCREEN_STATE_CHOOSING,
	SCREEN_STATE_CONFIRMING,
	SCREEN_STATE_INFO,
};

#define FONT_SMALL 0
#define FONT_NORMAL 2

#define MAZE_BG_PALETTE 14
#define MAZE_TILE_BACKSLASH 1
#define MAZE_TILE_SLASH 2
#define MAZE_DRIFT_PER_FRAME 0x20 // 8.8 fixed point, so one pixel every 8 frames

// Window rows: header 2, team 4, cards 5, detail 7, footer 2
#define TEAM_TOP_PX 16
#define TEAM_SLOT_WIDTH 48
#define TEAM_SLOT_HEIGHT 30
#define TEAM_SLOT_TOP 1
#define TEAM_ICON_Y (TEAM_TOP_PX + TEAM_SLOT_TOP + 13) // Icon art sits low in its 32x32 frame

#define CARD_WIDTH 72
#define CARD_GAP 6
#define CARD_MARGIN ((240 - CARD_WIDTH * MAZE_NUM_FORKS - CARD_GAP * (MAZE_NUM_FORKS - 1)) / 2)
#define CARD_HEIGHT 37
#define CARD_STRIPE_HEIGHT 3

#define DETAIL_MARGIN 6
#define DETAIL_TEXT_X (DETAIL_MARGIN + 8)
#define DETAIL_VALUE_X (DETAIL_MARGIN + 62)
#define DETAIL_HEIGHT 56
#define DETAIL_LINE_TOP 3
#define DETAIL_LINE_HEIGHT 13

struct MazeForkScreen
{
	u8* tilemapPtr;
	u8* mazeTilemapPtr;
	u8 cursor;
	u8 state;
	u8 iconSpriteIds[MAX_FRONTIER_TEAM_SIZE];
};

#define sMazeForkScreen (*((struct MazeForkScreen**) 0x203E038)) // Shared with gNewBS, unused outside battle

extern const u8 gText_MazeScreen_Title[];
extern const u8 gText_MazeScreen_Round[];
extern const u8 gText_MazeScreen_Hint[];
extern const u8 gText_MazeScreen_ConfirmHint[];
extern const u8 gText_MazeScreen_InfoHint[];
extern const u8 gText_MazeScreen_FoeBoonPrefix[];
extern const u8 gText_MazeScreen_MilestoneHint[];
extern const u8 gText_MazeDanger_Safe[];
extern const u8 gText_MazeDanger_Risky[];
extern const u8 gText_MazeDanger_Dark[];
extern const u8 gText_MazeDanger_Ace[];
extern const u8 gText_MazeDanger_Brain[];
extern const u8 gText_MazeScreen_OpponentLabel[];
extern const u8 gText_MazeScreen_BoonLabel[];
extern const u8 gText_MazeScreen_FoeBoonLabel[];
extern const u8 gText_MazeScreen_ChipsSuffix[];
extern const u8 gText_MazeScreen_Unknown[];
extern const u8 gText_MazeScreen_None[];
extern const u8 gText_MazeScreen_Any[];
extern const u8 gText_MazeScreen_TypeSuffix[];
extern const u8 gText_MazeScreen_LeadPrefix[];
extern const u8 gText_MazeScreen_RiskyChips[];
extern const u8 gText_MazeScreen_DarkChips[];
extern const u8 gText_MazeScreen_AceDetail[];
extern const u8 gText_MazeScreen_BrainDetail[];
extern const u8 gText_MazeType_Normal[], gText_MazeType_Fighting[], gText_MazeType_Flying[], gText_MazeType_Poison[];
extern const u8 gText_MazeType_Ground[], gText_MazeType_Rock[], gText_MazeType_Bug[], gText_MazeType_Ghost[];
extern const u8 gText_MazeType_Steel[], gText_MazeType_Fire[], gText_MazeType_Water[], gText_MazeType_Grass[];
extern const u8 gText_MazeType_Electric[], gText_MazeType_Psychic[], gText_MazeType_Ice[], gText_MazeType_Dragon[];
extern const u8 gText_MazeType_Dark[], gText_MazeType_Fairy[];

static const u8* const sMazeTypeNames[NUMBER_OF_MON_TYPES] =
{
	[TYPE_NORMAL] = gText_MazeType_Normal,
	[TYPE_FIGHTING] = gText_MazeType_Fighting,
	[TYPE_FLYING] = gText_MazeType_Flying,
	[TYPE_POISON] = gText_MazeType_Poison,
	[TYPE_GROUND] = gText_MazeType_Ground,
	[TYPE_ROCK] = gText_MazeType_Rock,
	[TYPE_BUG] = gText_MazeType_Bug,
	[TYPE_GHOST] = gText_MazeType_Ghost,
	[TYPE_STEEL] = gText_MazeType_Steel,
	[TYPE_FIRE] = gText_MazeType_Fire,
	[TYPE_WATER] = gText_MazeType_Water,
	[TYPE_GRASS] = gText_MazeType_Grass,
	[TYPE_ELECTRIC] = gText_MazeType_Electric,
	[TYPE_PSYCHIC] = gText_MazeType_Psychic,
	[TYPE_ICE] = gText_MazeType_Ice,
	[TYPE_DRAGON] = gText_MazeType_Dragon,
	[TYPE_DARK] = gText_MazeType_Dark,
	[TYPE_FAIRY] = gText_MazeType_Fairy,
};

static const struct WindowTemplate sMazeForkScreenWinTemplates[WINDOW_COUNT + 1] __attribute__((aligned(4))) =
{
	[WIN_HEADER] = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 2, .paletteNum = 15, .baseBlock = 1},
	[WIN_TEAM] = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 2, .width = 30, .height = 4, .paletteNum = 15, .baseBlock = 1 + 30 * 2},
	[WIN_CARDS] = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 6, .width = 30, .height = 5, .paletteNum = 15, .baseBlock = 1 + 30 * 6},
	[WIN_DETAIL] = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 11, .width = 30, .height = 7, .paletteNum = 15, .baseBlock = 1 + 30 * 11},
	[WIN_FOOTER] = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 18, .width = 30, .height = 2, .paletteNum = 15, .baseBlock = 1 + 30 * 18},
	[WIN_INFO] = {.bg = 0, .tilemapLeft = 0, .tilemapTop = 6, .width = 30, .height = 14, .paletteNum = 15, .baseBlock = 1 + 30 * 20}, // Ends at tile 1021, just under BG1's charblock 2
	DUMMY_WIN_TEMPLATE,
};

static const struct BgTemplate sMazeForkScreenBgTemplates[] =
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
	{
		.bg = 1,
		.charBaseIndex = 2, // Clear of the 601 window tiles from charblock 0 onwards
		.mapBaseIndex = 30,
		.screenSize = 0,
		.paletteMode = 0,
		.priority = 1,
		.baseTile = 0,
	},
};

static const u16 sMazeForkScreenPal[16] =
{
	[0] = RGB(0, 0, 0),
	[COLOUR_TEXT] = RGB(29, 30, 29),
	[COLOUR_PANEL_EDGE] = RGB(11, 15, 18),
	[COLOUR_TEXT_DIM] = RGB(17, 20, 22),
	[COLOUR_PANEL] = RGB(4, 6, 8),
	[COLOUR_TEXT_SHADOW] = RGB(1, 2, 3),
	[COLOUR_SAFE] = RGB(9, 23, 12),
	[COLOUR_SAFE_DEEP] = RGB(2, 9, 4),
	[COLOUR_RISKY] = RGB(30, 18, 5),
	[COLOUR_RISKY_DEEP] = RGB(12, 5, 1),
	[COLOUR_DARK] = RGB(21, 12, 29),
	[COLOUR_DARK_DEEP] = RGB(7, 2, 12),
	[COLOUR_GOLD] = RGB(31, 26, 9),
	[COLOUR_LABEL] = RGB(12, 25, 24),
	[COLOUR_BAND] = RGB(2, 3, 5),
	[COLOUR_BAND_EDGE] = RGB(12, 25, 24),
};

static const u16 sMazePatternPal[16] =
{
	[0] = RGB(3, 5, 6),
	[1] = RGB(6, 10, 12),
};

static const u16 sMazeForkScreenBackdrop = RGB(3, 5, 6);

// Text colour arrays are {background, foreground, shadow}
static const u8 sBandColour[] = {COLOUR_BAND, COLOUR_TEXT, COLOUR_TEXT_SHADOW};
static const u8 sBandAccentColour[] = {COLOUR_BAND, COLOUR_LABEL, COLOUR_TEXT_SHADOW};
static const u8 sPanelColour[] = {COLOUR_PANEL, COLOUR_TEXT, COLOUR_TEXT_SHADOW};
static const u8 sPanelDimColour[] = {COLOUR_PANEL, COLOUR_TEXT_DIM, COLOUR_TEXT_SHADOW};
static const u8 sLabelColour[] = {COLOUR_PANEL, COLOUR_LABEL, COLOUR_TEXT_SHADOW};
static const u8 sGoldColour[] = {COLOUR_PANEL, COLOUR_GOLD, COLOUR_TEXT_SHADOW};

// Per danger: {bright, deep}
static const u8 sDangerColours[][2] =
{
	[MAZE_DANGER_SAFE] = {COLOUR_SAFE, COLOUR_SAFE_DEEP},
	[MAZE_DANGER_RISKY] = {COLOUR_RISKY, COLOUR_RISKY_DEEP},
	[MAZE_DANGER_DARK] = {COLOUR_DARK, COLOUR_DARK_DEEP},
	[MAZE_DANGER_MILESTONE] = {COLOUR_GOLD, COLOUR_RISKY_DEEP},
};

static void Task_MazeForkScreen_FadeIn(u8 taskId);
static void Task_MazeForkScreen_HandleInput(u8 taskId);
static void CB2_MazeForkScreen(void);

static bool8 IsMilestoneScreen(void)
{
	return gMazeState.forks[0].danger == MAZE_DANGER_MILESTONE;
}

static bool8 IsBrainNext(void)
{
	return GetCurrentBattleFacilityStreak() + 1 == FRONTIER_SECOND_MILESTONE_STREAK;
}

// A filled box with a one-pixel edge and its corners knocked out, so it reads as rounded against the maze
static void DrawRoundedBox(u8 windowId, u8 x, u8 y, u8 width, u8 height, u8 fill, u8 edge)
{
	FillWindowPixelRect(windowId, PIXEL_FILL(edge), x, y, width, height);
	FillWindowPixelRect(windowId, PIXEL_FILL(fill), x + 1, y + 1, width - 2, height - 2);

	FillWindowPixelRect(windowId, PIXEL_FILL(0), x, y, 1, 1);
	FillWindowPixelRect(windowId, PIXEL_FILL(0), x + width - 1, y, 1, 1);
	FillWindowPixelRect(windowId, PIXEL_FILL(0), x, y + height - 1, 1, 1);
	FillWindowPixelRect(windowId, PIXEL_FILL(0), x + width - 1, y + height - 1, 1, 1);
}

static void PrintCentred(u8 windowId, u8 fontId, u8 left, u8 width, u8 y, const u8* colour, const u8* str)
{
	s16 x = left + (width - GetStringWidth(fontId, str, 0)) / 2;

	AddTextPrinterParameterized4(windowId, fontId, MathMax(x, left), y, 0, 0, colour, -1, str);
}

// ----------------------------------------------------------------------------
// Background maze
// ----------------------------------------------------------------------------

// Two 8x8 4bpp tiles, "\" and "/", each two pixels thick. Laid at random they make the classic diagonal maze.
static void LoadMazePatternTiles(void)
{
	u32 tiles[3][8];
	u32 x, y;

	Memset(tiles, 0, sizeof(tiles));

	for (y = 0; y < 8; ++y)
	{
		for (x = 0; x < 8; ++x)
		{
			if (x == y || x == (y + 1) % 8)
				tiles[MAZE_TILE_BACKSLASH][y] |= 1 << (x * 4);

			if (x == 7 - y || x == (8 - y) % 8)
				tiles[MAZE_TILE_SLASH][y] |= 1 << (x * 4);
		}
	}

	LoadBgTiles(1, tiles, sizeof(tiles), 0);
}

// Seeded from the round, so a round's maze looks the same if the screen is reopened from the summary
static void BuildMazePatternTilemap(void)
{
	u32 i;
	u16* map = (u16*) sMazeForkScreen->mazeTilemapPtr;
	u32 seed = 0x2F6E2B1 + GetCurrentBattleFacilityStreak() * 0x9E3779B9;

	for (i = 0; i < 32 * 32; ++i)
	{
		seed = seed * 1103515245 + 12345;
		map[i] = (((seed >> 16) & 1) ? MAZE_TILE_SLASH : MAZE_TILE_BACKSLASH) | (MAZE_BG_PALETTE << 12);
	}
}

// ----------------------------------------------------------------------------
// Drawing
// ----------------------------------------------------------------------------

static void PrintHeader(void)
{
	u8 round[24];
	u8* end;

	FillWindowPixelBuffer(WIN_HEADER, PIXEL_FILL(COLOUR_BAND));
	FillWindowPixelRect(WIN_HEADER, PIXEL_FILL(COLOUR_BAND_EDGE), 0, 15, 240, 1);
	AddTextPrinterParameterized4(WIN_HEADER, FONT_NORMAL, 8, 1, 0, 0, sBandColour, -1, gText_MazeScreen_Title);

	end = StringCopy(round, gText_MazeScreen_Round);
	*end++ = CHAR_SPACE;
	ConvertIntToDecimalStringN(end, GetCurrentBattleFacilityStreak() + 1, STR_CONV_MODE_LEFT_ALIGN, 4);
	AddTextPrinterParameterized4(WIN_HEADER, FONT_NORMAL, 232 - GetStringWidth(FONT_NORMAL, round, 0), 1, 0, 0, sBandAccentColour, -1, round);
	CopyWindowToVram(WIN_HEADER, COPYWIN_BOTH);
}

static u8 NumTeamSlots(void)
{
	return MathMax(1, MathMin(gPlayerPartyCount, MAX_FRONTIER_TEAM_SIZE));
}

static u8 TeamSlotLeft(u8 slot)
{
	u8 count = NumTeamSlots();
	u8 gap = 4;
	u8 total = count * TEAM_SLOT_WIDTH + (count - 1) * gap;

	return (240 - total) / 2 + slot * (TEAM_SLOT_WIDTH + gap);
}

static void PrintTeam(void)
{
	u32 i;

	FillWindowPixelBuffer(WIN_TEAM, PIXEL_FILL(0));

	for (i = 0; i < NumTeamSlots(); ++i)
		DrawRoundedBox(WIN_TEAM, TeamSlotLeft(i), TEAM_SLOT_TOP, TEAM_SLOT_WIDTH, TEAM_SLOT_HEIGHT, COLOUR_PANEL, COLOUR_PANEL_EDGE);

	CopyWindowToVram(WIN_TEAM, COPYWIN_BOTH);
}

static void CreateTeamIcons(void)
{
	u32 i;

	LoadMonIconPalettes();

	for (i = 0; i < MAX_FRONTIER_TEAM_SIZE; ++i)
	{
		u16 species = (i < gPlayerPartyCount) ? GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL) : SPECIES_NONE;

		sMazeForkScreen->iconSpriteIds[i] = MAX_SPRITES;

		if (species == SPECIES_NONE)
			continue;

		sMazeForkScreen->iconSpriteIds[i] = CreateMonIcon(species, SpriteCB_PokeIcon, TeamSlotLeft(i) + TEAM_SLOT_WIDTH / 2, TEAM_ICON_Y, 1,
														  GetMonData(&gPlayerParty[i], MON_DATA_PERSONALITY, NULL), FALSE);

		if (sMazeForkScreen->iconSpriteIds[i] < MAX_SPRITES)
			gSprites[sMazeForkScreen->iconSpriteIds[i]].oam.priority = 0; // Above the opaque panel fill on BG0
	}
}

static void DestroyTeamIcons(void)
{
	u32 i;

	for (i = 0; i < MAX_FRONTIER_TEAM_SIZE; ++i)
	{
		if (sMazeForkScreen->iconSpriteIds[i] < MAX_SPRITES)
			DestroyMonIcon(&gSprites[sMazeForkScreen->iconSpriteIds[i]]);

		sMazeForkScreen->iconSpriteIds[i] = MAX_SPRITES;
	}

	FreeMonIconPalettes();
}

static const u8* GetCardLabel(u8 forkId)
{
	switch (gMazeState.forks[forkId].danger)
	{
		case MAZE_DANGER_RISKY:
			return gText_MazeDanger_Risky;
		case MAZE_DANGER_DARK:
			return gText_MazeDanger_Dark;
		case MAZE_DANGER_MILESTONE:
			return IsBrainNext() ? gText_MazeDanger_Brain : gText_MazeDanger_Ace;
		default:
			return gText_MazeDanger_Safe;
	}
}

static void BufferChips(u8* dest, u8 forkId)
{
	u8* end = ConvertIntToDecimalStringN(dest, GetMazeForkChips(forkId), STR_CONV_MODE_LEFT_ALIGN, 3);

	end = StringCopy(end, gText_MazeScreen_ChipsSuffix);

	if (gMazeState.forks[forkId].danger == MAZE_DANGER_RISKY)
		StringCopy(end, gText_MazeScreen_RiskyChips);
	else if (gMazeState.forks[forkId].danger == MAZE_DANGER_DARK)
		StringCopy(end, gText_MazeScreen_DarkChips);
}

// The highlighted card is filled with its danger colour and raised; the others are dark with a coloured stripe
static void DrawCard(u8 forkId, u8 left, u8 width)
{
	u8 chips[24];
	const u8* colours = sDangerColours[gMazeState.forks[forkId].danger];
	bool8 selected = (forkId == sMazeForkScreen->cursor);
	u8 top = selected ? 0 : 2;

	BufferChips(chips, forkId);

	if (selected)
	{
		const u8 labelColour[] = {colours[0], COLOUR_TEXT, colours[1]};
		const u8 chipsColour[] = {colours[0], COLOUR_TEXT, colours[1]};

		DrawRoundedBox(WIN_CARDS, left, top, width, CARD_HEIGHT, colours[0], COLOUR_TEXT);
		PrintCentred(WIN_CARDS, FONT_NORMAL, left, width, top + 4, labelColour, GetCardLabel(forkId));
		PrintCentred(WIN_CARDS, FONT_SMALL, left, width, top + 20, chipsColour, chips);
	}
	else
	{
		const u8 labelColour[] = {COLOUR_PANEL, colours[0], COLOUR_TEXT_SHADOW};

		DrawRoundedBox(WIN_CARDS, left, top, width, CARD_HEIGHT - 2, COLOUR_PANEL, COLOUR_PANEL_EDGE);
		FillWindowPixelRect(WIN_CARDS, PIXEL_FILL(colours[0]), left + 2, top + 1, width - 4, CARD_STRIPE_HEIGHT);
		PrintCentred(WIN_CARDS, FONT_NORMAL, left, width, top + 5, labelColour, GetCardLabel(forkId));
		PrintCentred(WIN_CARDS, FONT_SMALL, left, width, top + 19, sGoldColour, chips);
	}
}

static void PrintCards(void)
{
	u32 i;

	FillWindowPixelBuffer(WIN_CARDS, PIXEL_FILL(0));

	if (gMazeState.numForks == 1)
		DrawCard(0, CARD_MARGIN, 240 - CARD_MARGIN * 2);
	else
	{
		for (i = 0; i < gMazeState.numForks; ++i)
			DrawCard(i, CARD_MARGIN + i * (CARD_WIDTH + CARD_GAP), CARD_WIDTH);
	}

	CopyWindowToVram(WIN_CARDS, COPYWIN_BOTH);
}

static void PrintDetailLine(u8 line, const u8* label, const u8* value, const u8* valueColour)
{
	u8 y = DETAIL_LINE_TOP + DETAIL_LINE_HEIGHT * line;

	if (label != NULL)
		AddTextPrinterParameterized4(WIN_DETAIL, FONT_NORMAL, DETAIL_TEXT_X, y, 0, 0, sLabelColour, -1, label);

	if (value != NULL)
		AddTextPrinterParameterized4(WIN_DETAIL, FONT_NORMAL, DETAIL_VALUE_X, y, 0, 0, valueColour, -1, value);
}

static void BufferClue(u8* dest, const struct MazeFork* fork)
{
	switch (fork->clue)
	{
		case MAZE_CLUE_TYPE:
			if (fork->clueType < NUMBER_OF_MON_TYPES && sMazeTypeNames[fork->clueType] != NULL)
			{
				StringCopy(dest, sMazeTypeNames[fork->clueType]);
				StringAppend(dest, gText_MazeScreen_TypeSuffix);
				return;
			}
			break;
		case MAZE_CLUE_LEAD:
		{
			u8* end = StringCopy(dest, gText_MazeScreen_LeadPrefix);
			*end++ = CHAR_SPACE;
			GetSpeciesName(end, GetMazeSpreadSpecies(fork->leadSpread));
			return;
		}
	}

	StringCopy(dest, (fork->danger == MAZE_DANGER_DARK) ? gText_MazeScreen_Unknown : gText_MazeScreen_Any);
}

static void PrintDetail(void)
{
	const struct MazeFork* fork = &gMazeState.forks[sMazeForkScreen->cursor];
	u8 clue[40];

	FillWindowPixelBuffer(WIN_DETAIL, PIXEL_FILL(0));
	DrawRoundedBox(WIN_DETAIL, DETAIL_MARGIN, 0, 240 - DETAIL_MARGIN * 2, DETAIL_HEIGHT, COLOUR_PANEL, COLOUR_PANEL_EDGE);

	if (fork->danger == MAZE_DANGER_MILESTONE)
	{
		AddTextPrinterParameterized4(WIN_DETAIL, FONT_NORMAL, DETAIL_TEXT_X, 12, 0, 0, sPanelColour, -1,
									 IsBrainNext() ? gText_MazeScreen_BrainDetail : gText_MazeScreen_AceDetail);
	}
	else
	{
		bool8 dark = (fork->danger == MAZE_DANGER_DARK);
		const u8* foeBoon = dark ? gText_MazeScreen_Unknown
						  : (fork->foeBoon != MAZE_BOON_NONE) ? GetMazeBoonName(fork->foeBoon)
						  : gText_MazeScreen_None;

		BufferClue(clue, fork);
		PrintDetailLine(0, gText_MazeScreen_OpponentLabel, clue, dark ? sPanelDimColour : sPanelColour);
		PrintDetailLine(1, gText_MazeScreen_BoonLabel, GetMazeBoonName(fork->playerBoons[0]), sPanelColour);
		PrintDetailLine(2, NULL, GetMazeBoonName(fork->playerBoons[1]), sPanelColour); // Dark paths only
		PrintDetailLine(3, gText_MazeScreen_FoeBoonLabel, foeBoon, (fork->foeBoon == MAZE_BOON_NONE || dark) ? sPanelDimColour : sPanelColour);
	}

	CopyWindowToVram(WIN_DETAIL, COPYWIN_BOTH);
}

static void PrintFooter(void)
{
	const u8* hint = (sMazeForkScreen->state == SCREEN_STATE_CONFIRMING) ? gText_MazeScreen_ConfirmHint
				   : (sMazeForkScreen->state == SCREEN_STATE_INFO) ? gText_MazeScreen_InfoHint
				   : IsMilestoneScreen() ? gText_MazeScreen_MilestoneHint
				   : gText_MazeScreen_Hint;

	FillWindowPixelBuffer(WIN_FOOTER, PIXEL_FILL(COLOUR_BAND));
	FillWindowPixelRect(WIN_FOOTER, PIXEL_FILL(COLOUR_BAND_EDGE), 0, 0, 240, 1);
	PrintCentred(WIN_FOOTER, FONT_NORMAL, 0, 240, 2, sBandColour, hint);
	CopyWindowToVram(WIN_FOOTER, COPYWIN_BOTH);
}

#define INFO_MARGIN 6
#define INFO_TEXT_X (INFO_MARGIN + 8)
#define INFO_NAME_HEIGHT 14
#define INFO_DESC_LINE_HEIGHT 14 // Font 2's line advance

// One boon's name, then its two-line description. Returns the y the next entry starts at.
static u8 PrintInfoEntry(u8 y, const u8* prefix, u8 boon)
{
	u8 name[40];
	u8* end = name;

	if (prefix != NULL)
	{
		end = StringCopy(name, prefix);
		*end++ = CHAR_SPACE;
	}

	StringCopy(end, GetMazeBoonName(boon));
	AddTextPrinterParameterized4(WIN_INFO, FONT_NORMAL, INFO_TEXT_X, y, 0, 0, sLabelColour, -1, name);
	AddTextPrinterParameterized4(WIN_INFO, FONT_NORMAL, INFO_TEXT_X, y + INFO_NAME_HEIGHT, 0, 0, sPanelColour, -1, GetMazeBoonDescription(boon));
	return y + INFO_NAME_HEIGHT + INFO_DESC_LINE_HEIGHT * 2 + 2;
}

// Everything on the highlighted path, spelled out. A Dark path's foe boon stays hidden here too.
static void ShowInfoPopup(void)
{
	const struct MazeFork* fork = &gMazeState.forks[sMazeForkScreen->cursor];
	u8 y = 4;

	FillWindowPixelBuffer(WIN_INFO, PIXEL_FILL(0));
	DrawRoundedBox(WIN_INFO, INFO_MARGIN, 0, 240 - INFO_MARGIN * 2, 110, COLOUR_PANEL, COLOUR_LABEL);

	if (fork->playerBoons[0] != MAZE_BOON_NONE)
		y = PrintInfoEntry(y, NULL, fork->playerBoons[0]);

	if (fork->playerBoons[1] != MAZE_BOON_NONE)
		y = PrintInfoEntry(y, NULL, fork->playerBoons[1]);

	if (fork->danger == MAZE_DANGER_DARK)
	{
		u8 text[24];

		u8* end = StringCopy(text, gText_MazeScreen_FoeBoonPrefix);

		*end++ = CHAR_SPACE;
		StringCopy(end, gText_MazeScreen_Unknown);
		AddTextPrinterParameterized4(WIN_INFO, FONT_NORMAL, INFO_TEXT_X, y, 0, 0, sPanelDimColour, -1, text);
	}
	else if (fork->foeBoon != MAZE_BOON_NONE)
		PrintInfoEntry(y, gText_MazeScreen_FoeBoonPrefix, fork->foeBoon);

	PutWindowTilemap(WIN_INFO);
	CopyWindowToVram(WIN_INFO, COPYWIN_BOTH);
}

static void HideInfoPopup(void)
{
	ClearWindowTilemap(WIN_INFO);
	PutWindowTilemap(WIN_CARDS);
	PutWindowTilemap(WIN_DETAIL);
	PutWindowTilemap(WIN_FOOTER);
	CopyBgTilemapBufferToVram(0);
}

static bool8 PathHasBoons(void)
{
	return !IsMilestoneScreen();
}

static void RedrawScreen(void)
{
	PrintHeader();
	PrintTeam();
	PrintCards();
	PrintDetail();
	PrintFooter();
}

// ----------------------------------------------------------------------------
// Flow
// ----------------------------------------------------------------------------

static void FreeScreenGraphics(void)
{
	DestroyTeamIcons();
	FreeAllWindowBuffers();
	Free(sMazeForkScreen->tilemapPtr);
	Free(sMazeForkScreen->mazeTilemapPtr);
	sMazeForkScreen->tilemapPtr = NULL;
	sMazeForkScreen->mazeTilemapPtr = NULL;
}

static void Task_MazeForkScreen_FadeOutToField(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		FreeScreenGraphics();
		Free(sMazeForkScreen);
		sMazeForkScreen = NULL; // Shared with gNewBS, which battle code reads as "no battle struct" when NULL
		SetMainCallback2(CB2_ReturnToFieldContinueScript);
		DestroyTask(taskId);
	}
}

static void CB2_MazeForkScreen_ReturnFromSummary(void)
{
	gMain.state = 0;
	SetMainCallback2(CB2_MazeForkScreen);
}

static void Task_MazeForkScreen_FadeOutToSummary(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		// The struct stays allocated so the cursor survives the summary screen
		FreeScreenGraphics();
		ShowPokemonSummaryScreen(gPlayerParty, 0, gPlayerPartyCount - 1, CB2_MazeForkScreen_ReturnFromSummary, PSS_MODE_NORMAL);
		DestroyTask(taskId);
	}
}

static void Task_MazeForkScreen_FadeIn(u8 taskId)
{
	if (!gPaletteFade->active)
		gTasks[taskId].func = Task_MazeForkScreen_HandleInput;
}

static void LeaveForField(u8 taskId)
{
	BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
	gTasks[taskId].func = Task_MazeForkScreen_FadeOutToField;
}

static void Task_MazeForkScreen_HandleInput(u8 taskId)
{
	struct MazeForkScreen* screen = sMazeForkScreen;
	u16 newKeys = gMain.newKeys;

	if (screen->state == SCREEN_STATE_INFO)
	{
		if (newKeys & (L_BUTTON | B_BUTTON | A_BUTTON))
		{
			PlaySE(SE_SELECT);
			screen->state = SCREEN_STATE_CHOOSING;
			HideInfoPopup();
			PrintFooter();
		}
		return;
	}

	if (screen->state == SCREEN_STATE_CONFIRMING)
	{
		if (newKeys & A_BUTTON)
		{
			PlaySE(SE_SELECT);
			gMazeState.chosen = screen->cursor;
			LeaveForField(taskId);
		}
		else if (newKeys & B_BUTTON)
		{
			PlaySE(SE_SELECT);
			screen->state = SCREEN_STATE_CHOOSING;
			PrintFooter();
		}
		return;
	}

	if (gMain.newAndRepeatedKeys & (DPAD_LEFT | DPAD_RIGHT) && gMazeState.numForks > 1)
	{
		if (gMain.newAndRepeatedKeys & DPAD_LEFT)
			screen->cursor = (screen->cursor == 0) ? gMazeState.numForks - 1 : screen->cursor - 1;
		else
			screen->cursor = (screen->cursor + 1) % gMazeState.numForks;

		PlaySE(SE_SELECT);
		PrintCards();
		PrintDetail();
	}
	else if (newKeys & A_BUTTON)
	{
		PlaySE(SE_SELECT);

		if (IsMilestoneScreen())
		{
			gMazeState.chosen = 0;
			LeaveForField(taskId);
		}
		else
		{
			screen->state = SCREEN_STATE_CONFIRMING;
			PrintFooter();
		}
	}
	else if (newKeys & L_BUTTON && PathHasBoons())
	{
		PlaySE(SE_SELECT);
		screen->state = SCREEN_STATE_INFO;
		ShowInfoPopup();
		PrintFooter();
	}
	else if (newKeys & R_BUTTON)
	{
		PlaySE(SE_SELECT);
		BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
		gTasks[taskId].func = Task_MazeForkScreen_FadeOutToSummary;
	}
}

static void MainCB2_MazeForkScreen(void)
{
	RunTasks();
	AnimateSprites();
	BuildOamBuffer();
	UpdatePaletteFade();
	ChangeBgX(1, MAZE_DRIFT_PER_FRAME, 1);
	ChangeBgY(1, MAZE_DRIFT_PER_FRAME, 1);
}

static void VBlankCB_MazeForkScreen(void)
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

static void CB2_MazeForkScreen(void)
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
			sMazeForkScreen->tilemapPtr = Calloc(BG_SCREEN_SIZE);
			sMazeForkScreen->mazeTilemapPtr = Calloc(BG_SCREEN_SIZE);
			ResetBgsAndClearDma3BusyFlags(0);
			InitBgsFromTemplates(0, sMazeForkScreenBgTemplates, NELEMS(sMazeForkScreenBgTemplates));
			SetBgTilemapBuffer(0, sMazeForkScreen->tilemapPtr);
			SetBgTilemapBuffer(1, sMazeForkScreen->mazeTilemapPtr);
			gMain.state++;
			break;
		case 3:
			LoadPalette(&sMazeForkScreenBackdrop, 0, sizeof(sMazeForkScreenBackdrop));
			LoadPalette(sMazePatternPal, MAZE_BG_PALETTE * 16, sizeof(sMazePatternPal));
			LoadPalette(sMazeForkScreenPal, 0xF0, sizeof(sMazeForkScreenPal));
			LoadMazePatternTiles();
			BuildMazePatternTilemap();
			gMain.state++;
			break;
		case 4:
			InitWindows(sMazeForkScreenWinTemplates);
			DeactivateAllTextPrinters();
			for (u32 i = 0; i < WIN_INFO; ++i)
				PutWindowTilemap(i);
			gMain.state++;
			break;
		case 5:
			sMazeForkScreen->state = SCREEN_STATE_CHOOSING;
			RedrawScreen();
			CreateTeamIcons();
			CopyBgTilemapBufferToVram(0);
			CopyBgTilemapBufferToVram(1);
			ShowBg(0);
			ShowBg(1);
			gMain.state++;
			break;
		case 6:
			BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
			gMain.state++;
			break;
		case 7:
			SetVBlankCallback(VBlankCB_MazeForkScreen);
			CreateTask(Task_MazeForkScreen_FadeIn, 0);
			SetMainCallback2(MainCB2_MazeForkScreen);
			gMain.state = 0;
			break;
	}
}

static void Task_OpenMazeForkScreen(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		sMazeForkScreen = Calloc(sizeof(struct MazeForkScreen));
		gMain.state = 0;
		SetMainCallback2(CB2_MazeForkScreen);
		DestroyTask(taskId);
	}
}

//@Details: Opens the Battle Maze fork screen. Use with callasm, followed by waitstate.
void OpenMazeForkScreen(void)
{
	FadeScreen(FADE_TO_BLACK, 0);
	CreateTask(Task_OpenMazeForkScreen, 0);
}
