#ifndef GUARD_NAMING_SCREEN_H
#define GUARD_NAMING_SCREEN_H

#include "global.h"

/*
 * The naming screen is the compiled B2W2 screen from automation/patches/8, not vanilla.
 * Its code and data live at 0x8F80000-0x8F836B0; src/bw_naming_screen.c patches it.
 */

enum
{
	NAMING_SCREEN_PLAYER,
	NAMING_SCREEN_BOX,
	NAMING_SCREEN_CAUGHT_MON,
	NAMING_SCREEN_NAME_RATER,
	NAMING_SCREEN_RIVAL,

	//New
	NAMING_SCREEN_CHOOSE_NUMBER,
	NAMING_SCREEN_ENTER_PHRASE,
	NAMING_SCREEN_ENTER_PASSWORD,
	NAMING_SCREEN_ENTER_5_CHAR_PASSWORD,
	NAMING_SCREEN_ENTER_SPECIES_NAME,
	NAMING_SCREEN_COUNT,
};

//The patch's own templates are 16 bytes (a Spanish title follows), but it only reads up to title
struct NamingScreenTemplate
{
	u8 copyExistingString;
	u8 maxChars;
	u8 iconFunction;
	u8 addGenderIcon;
	u8 initialPage; //Ignored: the patch always opens on the upper-case page
	const u8 *title;
};

struct NamingScreenData
{
	/*0x00*/ u8 textBuffer[0x10];
	/*0x10*/ u8 state;
	/*0x11*/ u8 windows[5];
	/*0x16*/ u16 inputCharBaseXPos;
	/*0x18*/ u16 bg2vOffset;
	/*0x1A*/ u8 bldAlphaTg;
	/*0x1B*/ u8 currentPage;
	/*0x1C*/ u8 cursorSpriteId;
	/*0x1D*/ u8 selectBtnFrameSpriteId;
	/*0x1E*/ u8 keyRepeatStartDelayCopy;
	/*0x20*/ const struct NamingScreenTemplate *template;
	/*0x24*/ u8 templateNum;
	/*0x25*/ u8 typedCharThisFrame; //Struct padding the patch never touches; set by NamingScreen_PreHandleInput
	/*0x26*/ u8 deleteFlashTimer; //Also padding. Malloc'd, not zeroed: a stale count only ends the first flash early
	/*0x28*/ u8 *destBuffer;
	/*0x2C*/ u16 monSpecies;
	/*0x2E*/ u16 monGender;
	/*0x30*/ u32 monPersonality;
	/*0x34*/ MainCallback returnCallback;
};

enum
{
	MAIN_STATE_BEGIN_FADE_IN,
	MAIN_STATE_WAIT_FADE_IN,
	MAIN_STATE_HANDLE_INPUT,
	MAIN_STATE_MOVE_TO_OK_BUTTON,
	MAIN_STATE_START_PAGE_SWAP,
	MAIN_STATE_WAIT_PAGE_SWAP,
	MAIN_STATE_SAVE_NAME,
	MAIN_STATE_WAIT_SENT_TO_PC_MESSAGE,
	MAIN_STATE_BEGIN_FADE_OUT,
	MAIN_STATE_WAIT_FADE_OUT_AND_EXIT,
};

u8 __attribute__((long_call)) DoNamingScreen(u8 caseId, u8* dst, u16 monSpecies, u8 monGender, u32 monPersonality, void (*callback)(void));

#endif // GUARD_NAMING_SCREEN_H
