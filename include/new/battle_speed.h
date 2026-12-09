#ifndef GUARD_BATTLE_SPEED_H
#define GUARD_BATTLE_SPEED_H

struct MusicPlayerInfo;

void __attribute__((long_call)) BattleMainCB1(void); //Vanilla, address in BPRE.ld

void NewBattleMainCB2(void); //Hooked over the vanilla BattleMainCB2

bool8 IsCryPlayingOrClearCrySongs_BattleSpeed(void); //Hooked over the vanilla IsCryPlayingOrClearCrySongs
void StopCryAndClearCrySongs_BattleSpeed(void); //Hooked over the vanilla StopCryAndClearCrySongs
void PlayFanfare_BattleSpeed(u16 songNum); //Hooked over the vanilla PlayFanfare
void Task_Fanfare_BattleSpeed(u8 taskId); //Hooked over the vanilla Task_Fanfare
bool8 IsCryPlaying_BattleSpeed(void); //Hooked over the vanilla IsCryPlaying
void SoundTask_WaitForCry_BattleSpeed(u8 taskId); //Hooked over the vanilla SoundTask_WaitForCry

bool8 IsBattleSpedUp(void); //Battle Speed is above 1x for this battle, so it doesn't wait on cries
bool8 BattleSpeedHoldsVBlank(void); //Called from VBlankCB_Battle in the V-Blank interrupt; TRUE means present nothing this V-Blank

void MPlayImmInitSafe(struct MusicPlayerInfo* mplayInfo); //Hooked over the vanilla m4aMPlayImmInit

#endif
