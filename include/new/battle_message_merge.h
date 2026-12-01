#pragma once

#include "../global.h"

/**
 * \file battle_message_merge.h
 * \brief Holds back stat change messages and animations so one action's changes print as a single
 *		  message alongside its animation, and lets status/item messages print during their animation.
 */

//Exported Functions
bool8 MessageMergeActive(void);
void RecordStatChangeForMessage(u8 bank, u8 statId, s8 amount);
void RecordAbilityStatRaiseForMessage(void);
bool8 TryQueueStatMessage(const u16* table);
bool8 TryDeferStatAnim(u8 bank, u16 animArg);
bool8 WaitForConcurrentText(u16 delay);
bool8 HoldPrintForMessageMerge(u16 stringId, u8 bank);
u8 TakeConcurrentPrintBank(u8 bank);
bool8 TryRunDeferredPrint(void);
void ConsumeSharedStatAnimFlag(void);

//Functions Hooked In
void RunBattleScriptCommands(void);
void RunBattleScriptCommands_PopCallbacksStack(void);
void atkFF37_printstringconcurrent(void);
void atkFF38_nextprintconcurrent(void);
void atkFF39_concurrentprintfallback(void);
void atkFF3A_waitconcurrentprint(void);
void InitStatsChangeAnimation(u8 taskId);
