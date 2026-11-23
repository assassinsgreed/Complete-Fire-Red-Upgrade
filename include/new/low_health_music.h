#pragma once

#include "../global.h"

/**
 * \file low_health_music.h
 * \brief Black/White-style low HP music: the music patch's BW low HP track replaces the battle
 *		  theme while a player-side Pokemon is in the red, and the theme comes back once none are.
 */

//Exported Functions
void PlayBattleBGM(u16 songNum);
void FreeLowHpMusicState(void);

//Hooked In Functions
void HandleLowHpMusicChange_BW(struct Pokemon* mon, u8 bank);
void BattleStopLowHpSound_BW(void);
