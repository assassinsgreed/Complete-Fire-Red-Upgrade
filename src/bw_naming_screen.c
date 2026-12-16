#include "defines.h"
#include "../include/field_specials.h"
#include "../include/main.h"
#include "../include/menu.h"
#include "../include/naming_screen.h"
#include "../include/new_menu_helpers.h"
#include "../include/pokemon_storage_system.h"
#include "../include/sound.h"
#include "../include/string_util.h"
#include "../include/text.h"
#include "../include/text_window.h"
#include "../include/window.h"
#include "../include/constants/flags.h"
#include "../include/constants/songs.h"
#include "../include/constants/vars.h"
#include "../include/new/pokemon_storage_system.h"
#include "../include/new/text.h"

/*
 * Fixes for the compiled B2W2 naming screen inserted by automation/patches/8. Addresses below
 * are inside that patch's blob; the hooks that reach this file are in assembly/hooks/bw_naming_screen_hooks.s.
 */

#define sPlayerNamingScreenTemplate (const struct NamingScreenTemplate*) 0x8F8368C
#define sPCBoxNamingTemplate (const struct NamingScreenTemplate*) 0x8F8367C
#define sMonNamingScreenTemplate (const struct NamingScreenTemplate*) 0x8F8366C
#define PrintTitleFunction_NoMon ((void (*)(void)) (0x8F806B4 | 1))
#define sNamingScreenTextColor ((const u8*) 0x8F83428)
#define Task_NamingScreenInput ((TaskFunc) (0x8F800D8 | 1))
#define sKeyboardChars ((const u8*) 0x8F83434) //[page][row][column]
#define sKeyboardUpperTilemap ((const u32*) 0x8F82484) //LZ77
#define sKeyboardLowerTilemap ((const u32*) 0x8F82378) //LZ77
#define sKeyboardSymbolsTilemap ((const u32*) 0x8F82258) //LZ77
#define sNamingScreenBgPal ((const u16*) 0x8F82158)
#define sTabPal ((const u16*) 0x8F82178)
#define sTabHighlightPal ((const u16*) 0x8F82138)
#define gText_RivalsName ((const u8*) 0x8418E69)

#define KEYBOARD_TILEMAP_VRAM ((void*) 0x600DA00)
#define KEYBOARD_ROWS 3
#define KEYBOARD_COLS 12
#define BUTTON_ROW 3 //Its columns 0-2 are the page tabs, in page order
#define NUM_PAGES 3
#define DELETE_BUTTON_PAL 4 //BG palette; OK is 5
#define DELETE_FLASH_FRAMES 8

enum //The patch's page order; a page swap always advances to (page + 1) % 3
{
	KBPAGE_UPPER,
	KBPAGE_LOWER,
	KBPAGE_SYMBOLS,
};

enum //gTasks[input task].data[1]
{
	KBEVENT_PRESSED_A = 5,
	KBEVENT_PRESSED_B,
	KBEVENT_PRESSED_SELECT = 8,
	KBEVENT_PRESSED_START,
};

enum //The patch's icon functions
{
	ICON_NONE,
	ICON_PLAYER,
	ICON_PC,
	ICON_MON, //Species 0, which the number and prompt callers pass, is the "?" icon
	ICON_RIVAL,
};

#define TITLE_FONT 1
#define WIN_TITLE 3
#define WIN_MESSAGE 0 //The patch never draws its window 0 after creating it, so the slot holds the message window's id

//The patch has no message window, so the "sent to PC" message gets one shaped like the field's.
//BG0's tiles are used only by the patch's windows, and the patch never draws windows 0/1 (tiles 0-0x12F),
//so the message and its frame live there. Tile 0 stays blank: every empty BG0 map entry points at it.
#define MESSAGE_WINDOW_TILE 0x1
#define MESSAGE_FRAME_TILE 0x70 //Past the message window's 27x4 tiles; the frame is 20 tiles
#define MESSAGE_FRAME_PAL 15

static const struct WindowTemplate sSentToPcMessageWindowTemplate __attribute__((aligned(4))) =
{
	.bg = 0,
	.tilemapLeft = 2,
	.tilemapTop = 15,
	.width = 27,
	.height = 4,
	.paletteNum = MESSAGE_FRAME_PAL,
	.baseBlock = MESSAGE_WINDOW_TILE,
};

extern const u8 gText_NamingScreen_MonsNickname[];
extern const u8 gText_PkmnTransferredSomeonesPC[];
extern const u8 gText_PkmnTransferredLanasPC[];
extern const u8 gText_PkmnBoxSomeonesPCFull[];
extern const u8 gText_PkmnBoxLanasPCFull[];

extern const u8 gText_EnterNumber[];
static const struct NamingScreenTemplate sChooseNumberNamingScreenTemplate =
{
	.copyExistingString = 0,
	.maxChars = 4, //Max 9999 - should be preloaded
	.iconFunction = ICON_MON,
	.addGenderIcon = 0,
	.initialPage = 0,
	.title = gText_EnterNumber,
};

extern const u8 gText_EnterPhrase[];
static const struct NamingScreenTemplate sEnterPhraseNamingScreenTemplate =
{
	.copyExistingString = 0,
	.maxChars = 12,
	.iconFunction = ICON_MON,
	.addGenderIcon = 0,
	.initialPage = 0,
	.title = gText_EnterPhrase,
};

extern const u8 gText_EnterPassword[];
static const struct NamingScreenTemplate sEnterPasswordNamingScreenTemplate =
{
	.copyExistingString = 0,
	.maxChars = 12,
	.iconFunction = ICON_MON,
	.addGenderIcon = 0,
	.initialPage = 0,
	.title = gText_EnterPassword,
};

static const struct NamingScreenTemplate sEnter5CharPasswordNamingScreenTemplate =
{
	.copyExistingString = 0,
	.maxChars = 5,
	.iconFunction = ICON_PC,
	.addGenderIcon = 0,
	.initialPage = 0,
	.title = gText_EnterPassword,
};

extern const u8 gText_EnterSpeciesName[];
static const struct NamingScreenTemplate sEnterSpeciesNamingScreenTemplate =
{
	.copyExistingString = 0,
	.maxChars = 13,
	.iconFunction = ICON_MON,
	.addGenderIcon = 0,
	.initialPage = 0,
	.title = gText_EnterSpeciesName,
};

//The patch's own rival template has no icon, though the patch ships the rival icon function
static const struct NamingScreenTemplate sRivalNamingScreenTemplateWithIcon =
{
	.copyExistingString = 0,
	.maxChars = 7, //The rival name buffer is 8 bytes
	.iconFunction = ICON_RIVAL,
	.addGenderIcon = 0,
	.initialPage = 0,
	.title = gText_RivalsName,
};

//The patch's own tables only have the five vanilla entries
const struct NamingScreenTemplate* const sNamingScreenTemplates[NAMING_SCREEN_COUNT] =
{
	[NAMING_SCREEN_PLAYER] = sPlayerNamingScreenTemplate,
	[NAMING_SCREEN_BOX] = sPCBoxNamingTemplate,
	[NAMING_SCREEN_CAUGHT_MON] = sMonNamingScreenTemplate,
	[NAMING_SCREEN_NAME_RATER] = sMonNamingScreenTemplate,
	[NAMING_SCREEN_RIVAL] = &sRivalNamingScreenTemplateWithIcon,
	[NAMING_SCREEN_CHOOSE_NUMBER] = &sChooseNumberNamingScreenTemplate,
	[NAMING_SCREEN_ENTER_PHRASE] = &sEnterPhraseNamingScreenTemplate,
	[NAMING_SCREEN_ENTER_PASSWORD] = &sEnterPasswordNamingScreenTemplate,
	[NAMING_SCREEN_ENTER_5_CHAR_PASSWORD] = &sEnter5CharPasswordNamingScreenTemplate,
	[NAMING_SCREEN_ENTER_SPECIES_NAME] = &sEnterSpeciesNamingScreenTemplate,
};

void NamingScreen_PrintMonTitle(void);
static void PrintNumberTitleAndOpenSymbols(void);
void (*const sNamingScreenTitlePrintingFuncs[NAMING_SCREEN_COUNT])(void) =
{
	[NAMING_SCREEN_PLAYER] = PrintTitleFunction_NoMon,
	[NAMING_SCREEN_BOX] = PrintTitleFunction_NoMon,
	[NAMING_SCREEN_CAUGHT_MON] = NamingScreen_PrintMonTitle,
	[NAMING_SCREEN_NAME_RATER] = NamingScreen_PrintMonTitle,
	[NAMING_SCREEN_RIVAL] = PrintTitleFunction_NoMon,
	[NAMING_SCREEN_CHOOSE_NUMBER] = PrintNumberTitleAndOpenSymbols,
	[NAMING_SCREEN_ENTER_PHRASE] = PrintTitleFunction_NoMon,
	[NAMING_SCREEN_ENTER_PASSWORD] = PrintTitleFunction_NoMon,
	[NAMING_SCREEN_ENTER_5_CHAR_PASSWORD] = PrintTitleFunction_NoMon,
	[NAMING_SCREEN_ENTER_SPECIES_NAME] = PrintTitleFunction_NoMon,
};

void NamingScreen_PrintMonTitle(void)
{
	u8 windowId = gNamingScreenData->windows[WIN_TITLE];
	u8 title[0x30];

	StringCopy(title, gSpeciesNames[gNamingScreenData->monSpecies]);
	StringAppend(title, gText_NamingScreen_MonsNickname);

	FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
	AddTextPrinterParameterized3(windowId, TITLE_FONT, 1, 1, sNamingScreenTextColor, -1, title);
	CopyWindowToVram(windowId, COPYWIN_BOTH);
	PutWindowTilemap(windowId);
}

//The nickname screen runs before the battle gives the mon, so the destination has to be worked out
//here, the way SendMonToPC will pick it (vanilla's predictor at 0x80CC7F8 only knows 14 uncompressed boxes).
static void PredictBoxForCaughtMon(void)
{
	u32 boxNo, boxPos;

	SetPCBoxToSendMon(VarGet(VAR_PC_BOX_TO_SEND_MON));
	boxNo = StorageGetCurrentBox();

	do
	{
		for (boxPos = 0; boxPos < IN_BOX_COUNT; ++boxPos)
		{
			if (GetCompressedMonPtr(boxNo, boxPos)->substruct0.species == SPECIES_NONE)
			{
				if (GetPCBoxToSendMon() != boxNo)
					FlagClear(FLAG_SHOWN_BOX_WAS_FULL_MESSAGE);
				VarSet(VAR_PC_BOX_TO_SEND_MON, boxNo);
				return;
			}
		}

		if (++boxNo == TOTAL_BOXES_COUNT)
			boxNo = 0;
	} while (boxNo != StorageGetCurrentBox());
}

//Same message and selection as the battle-side one in src/catching.c
void NamingScreen_ShowSentToPcMessage(void)
{
	static const u8* const sTransferredToPCMessages[] =
	{
		gText_PkmnTransferredSomeonesPC,
		gText_PkmnTransferredLanasPC,
		gText_PkmnBoxSomeonesPCFull,
		gText_PkmnBoxLanasPCFull,
	};
	u8 windowId;
	u8 stringToDisplay = 0;

	PredictBoxForCaughtMon();
	StringCopy(gStringVar1, GetBoxNamePtr(VarGet(VAR_PC_BOX_TO_SEND_MON)));
	StringCopy(gStringVar2, gNamingScreenData->destBuffer);
	if (ShouldShowBoxWasFullMessage())
	{
		StringCopy(gStringVar3, GetBoxNamePtr(GetPCBoxToSendMon()));
		stringToDisplay = 2;
	}

	if (FlagGet(FLAG_SYS_NOT_SOMEONES_PC))
		++stringToDisplay;

	StringExpandPlaceholders(gStringVar4, sTransferredToPCMessages[stringToDisplay]);

	//Freed with the patch's windows when the screen exits
	windowId = AddWindow(&sSentToPcMessageWindowTemplate);
	gNamingScreenData->windows[WIN_MESSAGE] = windowId;
	LoadMessageBoxGfx(windowId, MESSAGE_FRAME_TILE, MESSAGE_FRAME_PAL * 0x10);
	DrawDialogFrameWithCustomTileAndPalette(windowId, FALSE, MESSAGE_FRAME_TILE, MESSAGE_FRAME_PAL);
	gTextFlags.canABSpeedUpPrint = TRUE;
	AddTextPrinterParameterized2(windowId, 2, gStringVar4, GetTextSpeedSetting(), NULL, 2, 1, 3);
	CopyWindowToVram(windowId, COPYWIN_BOTH);
	gNamingScreenData->state = MAIN_STATE_WAIT_SENT_TO_PC_MESSAGE;
}

//The patch's own state 7 leaves as soon as the printer stops, so the message would never stay up
void NamingScreen_WaitSentToPcMessage(void)
{
	RunTextPrinters();

	if (!IsTextPrinterActive(gNamingScreenData->windows[WIN_MESSAGE]) && JOY_NEW(A_BUTTON))
		gNamingScreenData->state = MAIN_STATE_BEGIN_FADE_OUT;
}

static bool8 IsNumberEntry(void)
{
	return gNamingScreenData->templateNum == NAMING_SCREEN_CHOOSE_NUMBER;
}

static bool8 ShouldAutoSwapToLowerCase(void)
{
	#ifdef AUTO_NAMING_SCREEN_SWAP
	switch (gNamingScreenData->templateNum)
	{
		case NAMING_SCREEN_CHOOSE_NUMBER:
		case NAMING_SCREEN_ENTER_PHRASE:
		case NAMING_SCREEN_ENTER_PASSWORD:
		case NAMING_SCREEN_ENTER_5_CHAR_PASSWORD:
			return FALSE;
		default:
			return TRUE;
	}
	#else
	return FALSE;
	#endif
}

static u8 GetTextLength(void)
{
	u8 i;

	for (i = 0; i < gNamingScreenData->template->maxChars; ++i)
	{
		if (gNamingScreenData->textBuffer[i] == EOS)
			break;
	}

	return i;
}

static void GetCursorPos(s16* col, s16* row)
{
	struct Sprite* cursor = &gSprites[gNamingScreenData->cursorSpriteId];

	*col = cursor->data[0];
	*row = cursor->data[1];
}

//The patch draws the current page's tab with the same palette it flashes buttons with when pressed,
//so it looked hovered. The shown page gets its own colour; the highlight follows the cursor.
static void UpdateTabPalettesForPage(u8 shownPage)
{
	u32 i;
	s16 col, row;
	u16 activePal[16];
	u8 hoveredTab = 0xFF;

	GetCursorPos(&col, &row);
	if (row == BUTTON_ROW && col >= 0 && col < NUM_PAGES)
		hoveredTab = col;

	for (i = 0; i < 16; ++i)
		activePal[i] = sTabPal[i];

	//The tab body; the remaining colours are its label and outline
	activePal[2] = RGB(19, 25, 31);
	activePal[3] = RGB(15, 21, 29);
	activePal[4] = RGB(11, 17, 26);
	activePal[5] = RGB(9, 14, 23);

	for (i = 0; i < NUM_PAGES; ++i)
	{
		const u16* pal;

		if (i == hoveredTab)
			pal = sTabHighlightPal;
		else if (i == shownPage)
			pal = activePal;
		else
			pal = sTabPal;

		LoadPalette(pal, (i + 1) * 0x10, 0x20); //Tabs use BG palettes 1-3
	}
}

static void UpdateTabPalettes(void)
{
	UpdateTabPalettesForPage(gNamingScreenData->currentPage);
}

//Replaces the patch's tab refresh (hooked at its entry), which highlighted the current page's tab.
//Its callers (fade-in, the tab handlers before they pre-set the page) all have the shown page in currentPage.
void NamingScreen_RefreshTabPalettes(void)
{
	LoadPalette(sNamingScreenBgPal, 0, 0xD0);
	UpdateTabPalettes();
}

//Replaces the page-swap task step that loads the next keyboard (routinepointers), which also
//highlighted the incoming page's tab. During the swap currentPage still holds the old page.
bool8 NamingScreen_SwapTask_LoadNextKeyboard(struct Task* task)
{
	static const u32* const sKeyboardTilemaps[NUM_PAGES] =
	{
		[KBPAGE_UPPER] = sKeyboardUpperTilemap,
		[KBPAGE_LOWER] = sKeyboardLowerTilemap,
		[KBPAGE_SYMBOLS] = sKeyboardSymbolsTilemap,
	};
	u8 nextPage = (gNamingScreenData->currentPage + 1) % NUM_PAGES;

	LoadPalette(sNamingScreenBgPal, 0, 0xE0); //Also ends any button-press flash, as the patch did
	UpdateTabPalettesForPage(nextPage);
	LZ77UnCompVram(sKeyboardTilemaps[nextPage], KEYBOARD_TILEMAP_VRAM);
	++task->data[0];
	return FALSE;
}

//Number entry only ever shows the symbols page. The patch has always decompressed the upper-case
//keyboard by now and reset the page to it, but the screen is still faded out.
static void PrintNumberTitleAndOpenSymbols(void)
{
	PrintTitleFunction_NoMon();
	gNamingScreenData->currentPage = KBPAGE_SYMBOLS;
	LZ77UnCompVram(sKeyboardSymbolsTilemap, KEYBOARD_TILEMAP_VRAM);
	UpdateTabPalettes();
}

//Runs before the patch's MAIN_STATE_HANDLE_INPUT; TRUE skips it for this frame
bool8 NamingScreen_PreHandleInput(void)
{
	s16 col, row;
	u8 event = gTasks[FindTaskIdByFunc(Task_NamingScreenInput)].data[1];

	UpdateTabPalettes();
	GetCursorPos(&col, &row);

	//B lights Delete but no longer moves the cursor onto it (bytereplacement), so the patch's light,
	//which lasts until the next button press, would read as the cursor hovering there
	if (event == KBEVENT_PRESSED_B)
		gNamingScreenData->deleteFlashTimer = DELETE_FLASH_FRAMES;
	else if (gNamingScreenData->deleteFlashTimer != 0 && --gNamingScreenData->deleteFlashTimer == 0)
		LoadPalette(&sNamingScreenBgPal[DELETE_BUTTON_PAL * 16], DELETE_BUTTON_PAL * 16, 0x20);

	gNamingScreenData->typedCharThisFrame = (row < BUTTON_ROW && event == KBEVENT_PRESSED_A);

	//The patch's tab handlers don't check the event, so merely resting the cursor on a tab switched
	//pages. B, Select and Start take their own paths and never reach the tab handlers.
	if (row == BUTTON_ROW && col < NUM_PAGES
	&& event != KBEVENT_PRESSED_A && event != KBEVENT_PRESSED_B
	&& event != KBEVENT_PRESSED_SELECT && event != KBEVENT_PRESSED_START)
		return TRUE;

	if (IsNumberEntry())
	{
		if (event == KBEVENT_PRESSED_SELECT || (row == BUTTON_ROW && col < NUM_PAGES && event == KBEVENT_PRESSED_A))
		{
			PlaySE(SE_ERROR);
			return TRUE;
		}

		if (gNamingScreenData->typedCharThisFrame)
		{
			u8 character = sKeyboardChars[(gNamingScreenData->currentPage * KEYBOARD_ROWS + row) * KEYBOARD_COLS + col];

			if (character < PC_0 || character > PC_9)
			{
				PlaySE(SE_ERROR);
				gNamingScreenData->typedCharThisFrame = FALSE;
				return TRUE;
			}
		}
	}

	return FALSE;
}

//Runs before the patch's MAIN_STATE_START_PAGE_SWAP; TRUE cancels the swap
bool8 NamingScreen_PreStartPageSwap(void)
{
	if (IsNumberEntry()) //Belt and braces: the input hook already stops every way of getting here
	{
		gNamingScreenData->currentPage = KBPAGE_SYMBOLS; //A tab handler pre-sets the page before its target, then swaps
		gNamingScreenData->state = MAIN_STATE_HANDLE_INPUT;
		return TRUE;
	}

	//The patch's character handler always swaps to lower case after the first letter
	if (gNamingScreenData->typedCharThisFrame && !ShouldAutoSwapToLowerCase())
	{
		gNamingScreenData->state = (GetTextLength() >= gNamingScreenData->template->maxChars) ? MAIN_STATE_MOVE_TO_OK_BUTTON : MAIN_STATE_HANDLE_INPUT;
		return TRUE;
	}

	return FALSE;
}
