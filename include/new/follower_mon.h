#pragma once

#include "../global.h"

/**
 * \file follower_mon.c
 * \brief The party's lead Pokemon follows the player around the overworld, using the
 *        Follow Me engine in follow_me.c with a graphics id that resolves to the Pokemon's sprite.
 */

// Upper byte 0xFE is not an overworld table, so GetEventObjectGraphicsInfo can claim the whole id
#define FOLLOWER_MON_GFX_ID 0xFE00
#define FOLLOWER_MON_TILE_TAG 0x7F7E
#define FOLLOWER_MON_PAL_TAG 0x7F7F

struct FollowerMonSpeciesInfo
{
	u16 sheet; // gFollowerMonSheetOffsets index + 1, 0 for none
	u16 palette; // gFollowerMonPalettes index + 1
};

extern const u8 gFollowerMonSheetData[];
extern const u32 gFollowerMonSheetOffsets[];
extern const u16 gFollowerMonPalettes[][16];
extern const u16 gFollowerMonShinyPalettes[][16];
extern const struct FollowerMonSpeciesInfo gFollowerMonSpeciesInfo[NUM_SPECIES];
extern const u8 EventScript_FollowerMon[];

//Exported Functions
bool8 IsMonFollowerActive(void);
bool8 IsNPCFollowerActive(void);
bool8 IsFollowerMonEventObject(struct EventObject* eventObj);
const struct EventObjectGraphicsInfo* GetFollowerMonGraphicsInfo(void);
void LoadFollowerMonPalette(u8 paletteSlot);
void MonFollower_SpawnAvatar(void);
void MonFollower_Update(void);
bool8 MonFollower_HandleStowed(void);
bool8 MonFollower_HandleWarpPadStep(u8 state);
void MonFollower_Stow(void);
void MonFollower_Remove(void);
void FollowerMon_FollowDuringScript(void);
bool8 MonFollower_ShouldFollowDuringScript(void);
void FollowerMon_PlayCry(void);
void FollowerMon_RestoreStringVar1(void);
void FollowerMon_PickLine(void);

bool8 ShouldFollowerMonSlideIntoBattle(u8 battler);
void StartFollowerMonBattleSlideIn(u8 battler);

void sp0AF_DismountBicycleAndRecallFollower(void);
bool8 FldEff_UseFlyAndStowFollower(void);
