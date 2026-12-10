#pragma once

#include "../global.h"

/**
 * \file scripting.h
 * \brief Helpers for the hardware timer that specials 0x46 - 0x4D drive.
 */

//Exported Functions
void PauseScriptTimer(void);
void ResumeScriptTimer(void);
bool8 IsScriptTimerPaused(void);
bool8 IsScriptTimerCounting(void);
u16 sp04A_GetTimerValue(void);
