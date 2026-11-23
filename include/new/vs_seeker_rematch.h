#pragma once

#include "../global.h"

/**
 * \file vs_seeker_rematch.h
 * \brief VS Seeker rematches for ordinary beaten trainers. Every vanilla eligibility check is routed
 *		  through the Kanto-only rematch table, so the table lookups are replaced by hooks here and the
 *		  rematch reuses the trainer's own ID with a level-scaled, evolved team.
 */

//Exported Functions
bool8 IsVsSeekerRematchBattle(u16 trainerId);
const u8* TryGetVsSeekerRematchScript(const u8* normalScript);

//Hooked In Functions
u16 VsSeeker_GetTrainerIdFromScript(const u8* script);
u8 VsSeeker_GetNextAvailableRematchTrainer(const void* vanillaTable, u16 trainerId, u8* tableIndexOut);
bool8 VsSeeker_IsTrainerReadyForRematch(const void* vanillaTable, u16 trainerId);
void VsSeeker_ClearRematchStateAfterBattle(void);

//Exported Constants
extern const u8 EventScript_VsSeekerRematchSingle[];
extern const u8 EventScript_VsSeekerRematchDouble[];
