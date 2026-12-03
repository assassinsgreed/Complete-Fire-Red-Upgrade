#include "defines.h"
#include "../include/text.h"
#include "../include/new_menu_helpers.h"
#include "../include/window.h"
#include "../include/constants/songs.h"

extern struct TextPrinter sTextPrinters[];

bool8 IsAutoScrollEnabled(void)
{
	#if (defined AUTOSCROLL_TEXT_BY_HOLDING_R || defined DEBUG_AUTO_SCROLL)
	return TRUE;
	#endif

	#ifdef FLAG_SANDBOX_MODE
	if (FlagGet(FLAG_SANDBOX_MODE))
		return TRUE;
	#endif

	// #ifdef FLAG_NEW_GAME_PLUS
	// if (FlagGet(FLAG_NEW_GAME_PLUS))
	// 	return TRUE;
	// #endif

	#ifdef UNBOUND
	if (FlagGet(FLAG_SYS_GAME_CLEAR))
		return TRUE;
	#endif

	return FALSE;
}

#define TEXT_SPEED_INSTANT 0x7F //AddTextPrinter queues it as speed 1 (FixInstantTextOptionSpeed)

static const u8 sTextSpeedFrameDelays[] =
{
	[OPTIONS_TEXT_SPEED_SLOW] = 8,
	[OPTIONS_TEXT_SPEED_MID] = 4,
	[OPTIONS_TEXT_SPEED_FAST] = 1,
	#ifdef INSTANT_TEXT
	[OPTIONS_TEXT_SPEED_INSTANT] = TEXT_SPEED_INSTANT,
	#endif
};

//Replaces GetPlayerTextSpeedDelay/GetTextSpeedSetting (0x80F78A8), whose 3-entry table resets Instant to Mid
u8 GetTextSpeedFrameDelay(void)
{
	if (gSaveBlock2->optionsTextSpeed >= ARRAY_COUNT(sTextSpeedFrameDelays))
		gSaveBlock2->optionsTextSpeed = OPTIONS_TEXT_SPEED_MID;

	return sTextSpeedFrameDelays[gSaveBlock2->optionsTextSpeed];
}

static bool8 IsInstantTextOn(void)
{
	#ifdef INSTANT_TEXT
	return GetTextSpeedFrameDelay() == TEXT_SPEED_INSTANT;
	#else
	return FALSE;
	#endif
}

//Renders up to the next wait (button, scroll, pause) in one frame.
//Glyphs are only copied to VRAM once, after the burst.
static void RenderPrinterInstantly(struct TextPrinter* printer)
{
	u32 i;
	bool8 drewGlyph = FALSE;

	for (i = 0; i < 0x400; ++i)
	{
		u16 result = RenderFont(printer);

		if (result == 0)
		{
			drewGlyph = TRUE;
			if (printer->callback != NULL)
				printer->callback(&printer->printerTemplate, result);
		}
		else if (result == 3)
		{
			if (printer->callback != NULL)
				printer->callback(&printer->printerTemplate, result);
			break;
		}
		else if (result == 1)
		{
			printer->active = 0;
			break;
		}
	}

	if (drewGlyph)
		CopyWindowToVram(printer->printerTemplate.windowId, 2);
}

bool16 TextPrinterWaitWithDownArrow(struct TextPrinter *textPrinter)
{
	bool8 result = FALSE;
	if (gTextFlags.autoScroll != 0)
	{
		result = TextPrinterWaitAutoMode(textPrinter);
	}
	else
	{
		TextPrinterDrawDownArrow(textPrinter);
		if (JOY_NEW(A_BUTTON | B_BUTTON)
		|| (JOY_HELD(R_BUTTON) && IsAutoScrollEnabled()))
		{
			result = TRUE;
			PlaySE(SE_SELECT);
		}
	}

	return result;
}

bool16 TextPrinterWait(struct TextPrinter *textPrinter)
{
	bool16 result = FALSE;
	if (gTextFlags.autoScroll != 0)
	{
		result = TextPrinterWaitAutoMode(textPrinter);
	}
	else
	{
		if (JOY_NEW(A_BUTTON | B_BUTTON)
		|| (JOY_HELD(R_BUTTON) && IsAutoScrollEnabled()))
		{
			result = TRUE;
			PlaySE(SE_SELECT);
		}
	}

	return result;
}

bool8 __attribute__((long_call)) WaitForAorBPressOld(void);
bool8 WaitForAorBPress(void)
{
	if (JOY_HELD(R_BUTTON) && IsAutoScrollEnabled())
		return TRUE;

	return WaitForAorBPressOld();
}

bool8 ShouldCloseBattleLevelUpBox(void)
{
	return gMain.newKeys
		|| (JOY_HELD(R_BUTTON) && IsAutoScrollEnabled());
}

//Replaces RunTextPrinters (0x8002DE8). Glyphs are drawn through one global colour table that is only
//set when a printer starts, so anything else that draws text mid-message (the healthbox HP numbers
//during an HP drain) leaves the message drawing its remaining letters in the wrong colours. In battle,
//each printer's own colours are reloaded before it renders.
void RunTextPrintersWithOwnColors(void)
{
	u32 i;
	bool8 instant = IsInstantTextOn();

	for (i = 0; i < 0x20; ++i)
	{
		struct TextPrinter* printer = &sTextPrinters[i];
		u16 result;

		if (!printer->active)
			continue;

		//Once per printer is enough: colour codes in the text update the template and the table together
		if (gMain.inBattle)
			GenerateFontHalfRowLookupTable(printer->printerTemplate.fgColor, printer->printerTemplate.bgColor, printer->printerTemplate.shadowColor);

		//A printer with its own delay (a hard-coded slow speed) keeps it
		if (instant && printer->textSpeed == 0)
		{
			RenderPrinterInstantly(printer);
			continue;
		}

		result = RenderFont(printer);
		switch (result) {
			case 0:
				CopyWindowToVram(printer->printerTemplate.windowId, 2);
				//Fallthrough
			case 3:
				if (printer->callback != NULL)
					printer->callback(&printer->printerTemplate, result);
				break;
			case 1:
				printer->active = 0;
				break;
		}
	}
}
