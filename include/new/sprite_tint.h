#pragma once

#include "../global.h"

/**
 * \file sprite_tint.c
 * \brief Gives each Pokemon a small colour variation based on its personality.
 */

void TintPaletteByPersonality(u16* palette, u16 species, u32 personality);
