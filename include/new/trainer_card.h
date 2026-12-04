#pragma once

#include "../global.h"
#include "../constants/items.h"

#define ZCRYSTAL_COUNT (ITEM_FAIRIUM_Z - ITEM_NORMALIUM_Z + 1) //Type crystals only, not the signature ones

/**
 * \file trainer_card.h
 * \brief Amethyst's trainer card stars and back page stats.
 */

// Exported Functions
u32 GetEarnedTrainerCardStars(void);
void RestoreEarnedTrainerCardStars(u32 earnedStars);
u32 CountTypeZCrystalsObtained(void);
