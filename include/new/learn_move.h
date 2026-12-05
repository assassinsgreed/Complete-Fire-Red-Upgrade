#pragma once

#include "../global.h"

/**
 * \file learn_move.h
 * \brief Contains functions relating to Pokemon learning new moves. Also contains
 *		  functions for Evolution moves and the Move Relearner.
 */

//Exported Structs
struct MovePair
{
	u16 move;
	u16 num;
};

//Exported Functions
void GiveBoxMonInitialMoveset(struct BoxPokemon* boxMon);
u16 MonTryLearningNewMoveAfterEvolution(struct Pokemon* mon, bool8 firstMove);
u8 GetLevelUpMovesBySpecies(u16 species, u16* moves);
u8 GetLevelUpMovePairsBySpecies(u16 species, struct MovePair* moves);
u16 BuildLearnableMoveset(struct Pokemon* mon, u16* moves);
u16 BuildTMMoveset(struct Pokemon* mon, struct MovePair* moves);
u16 BuildTutorMoveset(struct Pokemon* mon, struct MovePair* moves);
u16 RandomizeMove(u16 move);

//Functions Hooked In
u16 MonTryLearningNewMove(struct Pokemon* mon, bool8 firstMove);
u8 GetMoveRelearnerMoves(struct Pokemon* mon, u16* moves);
u8 GetNumberOfRelearnableMoves(struct Pokemon* mon);
u16 GiveMoveToBoxMon(struct BoxPokemon *boxMon, u16 move);
void SetMonMoveSlot(struct Pokemon* mon, u16 move, u8 slot);
void InitLearnMoveFix(void);
bool8 CheckMoveRelearnerMoveLimit(u8 counter);
u16 GetMoveIdFromRelearnerStruct(u8 index);
void InitMoveRelearnerMoveIDs(void);
u8 GetRelearnableMoves(struct Pokemon* mon);
const u8* CopyMoveReminderMoveName(u8 cursor);
bool16 InitMoveRelearnerWindows(void);
bool8 MoveTutorMenu_HandleInput(void);

//Script Specials
void MoveTutorMenu_Open(void);

//Exported Constants
//Keep in sync with the .equ list at the top of assembly/overworld_scripts/common/move_tutors.s
enum MoveTutorMenus
{
	MOVE_TUTOR_MENU_TERRAIN,
	MOVE_TUTOR_MENU_FERROX,
	MOVE_TUTOR_MENU_HELEO,
	MOVE_TUTOR_MENU_DAIMYN,
	MOVE_TUTOR_MENU_LAPLAZ,
	MOVE_TUTOR_MENU_BRUCCIE,
	MOVE_TUTOR_MENU_EMRALDIN,
	MOVE_TUTOR_MENU_TSARVOSA,
	MOVE_TUTOR_MENU_UTEYA,
	MOVE_TUTOR_MENU_FRONTIER_1,
	MOVE_TUTOR_MENU_FRONTIER_2,
	MOVE_TUTOR_MENU_FRONTIER_3,
	MOVE_TUTOR_MENU_FRONTIER_4,
};

#define MAX_LEARNABLE_MOVES 50
