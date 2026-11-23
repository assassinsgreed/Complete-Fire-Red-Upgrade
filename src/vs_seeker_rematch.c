#include "defines.h"
#include "defines_battle.h"
#include "../include/event_object_movement.h"
#include "../include/constants/event_object_movement_constants.h"
#include "../include/constants/maps.h"
#include "../include/constants/trainer_classes.h"

#include "../include/new/multi.h"
#include "../include/new/vs_seeker_rematch.h"

extern const u8 EventScript_TryDoTwoOpponentRematchBattle[];

/*
vs_seeker_rematch.c
	Lets the VS Seeker rematch any beaten ordinary trainer. The vanilla scan, ready check and
	post-battle clear all look trainers up in FireRed's Kanto-only rematch table, so their table
	lookups are hooked here. A rematch keeps the trainer's own ID; build_pokemon.c scales the team.
*/

#define SCRIPT_CMD_CALL_IF 0x07
#define SCRIPT_CMD_COMPARE 0x21
#define SCRIPT_CMD_FACEPLAYER 0x5A
#define SCRIPT_CMD_TRAINERBATTLE 0x5C
#define SCRIPT_CMD_CHECKTRAINERFLAG 0x60
#define SCRIPT_CMD_LOCKALL 0x69
#define SCRIPT_CMD_LOCK 0x6A

// Exclude Gyms
static const u16 sVsSeekerExcludedMaps[] =
{
	MAP_RHODANZI_CITY_GYM,
	MAP_FERROX_VILLAGE_LIBRARY,
	MAP_DAIMYN_CITY_GYM,
	MAP_LAPLAZ_TOWN_GYM,
	MAP_BRUCCIE_VILLAGE_GYM,
	MAP_UTEYA_VILLAGE_GYM,
	MAP_HELEO_CITY_GYM_FLOODED,
	MAP_HELEO_CITY_GYM_DRAINED,
};

// Exclude special trainers
static const u8 sVsSeekerExcludedClasses[] =
{
	CLASS_PKMN_TRAINER_1,
	CLASS_PKMN_TRAINER_2,
	CLASS_SENSEI,
	CLASS_DISCIPLE,
	CLASS_PKMN_TRAINER_4,
	CLASS_CHALLENGER,
	CLASS_PKMN_TRAINER_3,
	CLASS_DEVELOPER,
	CLASS_GYM_TRAINEE,
	CLASS_TEAM_PLUTO_ADMIN,
	CLASS_TEAM_PLUTO_LEADER,
	CLASS_TEAM_PLUTO,
	CLASS_ELITE_4,
	CLASS_RIVAL,
	CLASS_RIVAL_2,
	CLASS_CHAMPION,
	CLASS_BATTLE_FRONTIER_ACE,
	CLASS_BATTLE_FRONTIER_BRAIN,
	CLASS_PKMN_PROF,
	CLASS_PLAYER,
};

//Indexed by facing direction; keeps the trainer the player just fought turned towards them
static const u8 sFaceDirectionMovementTypes[] =
{
	MOVEMENT_TYPE_FACE_DOWN,
	MOVEMENT_TYPE_FACE_DOWN,
	MOVEMENT_TYPE_FACE_UP,
	MOVEMENT_TYPE_FACE_LEFT,
	MOVEMENT_TYPE_FACE_RIGHT,
};

static bool8 IsOnVsSeekerExcludedMap(void)
{
	u16 currentMap = (gSaveBlock1->location.mapGroup << 8) | gSaveBlock1->location.mapNum;

	for (u32 i = 0; i < ARRAY_COUNT(sVsSeekerExcludedMaps); ++i)
	{
		if (sVsSeekerExcludedMaps[i] == currentMap)
			return TRUE;
	}

	return FALSE;
}

static bool8 IsVsSeekerExcludedClass(u8 trainerClass)
{
	for (u32 i = 0; i < ARRAY_COUNT(sVsSeekerExcludedClasses); ++i)
	{
		if (sVsSeekerExcludedClasses[i] == trainerClass)
			return TRUE;
	}

	return FALSE;
}

static bool8 IsTrainerEligibleForVsSeekerRematch(u16 trainerId)
{
	return trainerId != 0
		&& !IsVsSeekerExcludedClass(gTrainers[trainerId].trainerClass)
		&& !IsOnVsSeekerExcludedMap();
}

// Some trainer scripts turn the pair towards the player (compare + call_if) or lock first, so the
// vanilla "trainerbattle is the first command" read returned garbage and the scan showed the
// unfought "!" for beaten trainers. goto_if is deliberately not skipped: a beaten trainer that
// branches away (checktrainerflag + goto_if) never reaches the trainerbattle, so can't be rematched.
static const u8* FindTrainerBattleCommand(const u8* script)
{
	if ((u32) script < 0x8000000 || (u32) script >= 0xA000000)
		return NULL;

	for (u32 i = 0; i < 8; ++i)
	{
		switch (*script) {
			case SCRIPT_CMD_TRAINERBATTLE:
				return script;
			case SCRIPT_CMD_LOCKALL:
			case SCRIPT_CMD_LOCK:
			case SCRIPT_CMD_FACEPLAYER:
				script += 1;
				break;
			case SCRIPT_CMD_COMPARE:
				script += 5;
				break;
			case SCRIPT_CMD_CALL_IF:
				script += 6;
				break;
			default:
				return NULL;
		}
	}

	return NULL;
}

// Two-opponent scripts carry trainer A's ID for both NPCs, so both read as the same trainer
static u16 GetTrainerIdFromScript(const u8* script)
{
	const u8* trainerBattle = FindTrainerBattleCommand(script);

	if (trainerBattle != NULL)
		return T1_READ_16(trainerBattle + 2);

	// Still report a beaten trainer as beaten so the scan doesn't show the unfought "!"
	if ((u32) script >= 0x8000000 && (u32) script < 0xA000000 && script[0] == SCRIPT_CMD_CHECKTRAINERFLAG)
		return T1_READ_16(script + 1);

	return 0;
}

// Hooked at 0x810D074 (GetTrainerFlagFromScript), which the vanilla scan uses for every trainer NPC
u16 VsSeeker_GetTrainerIdFromScript(const u8* script)
{
	return GetTrainerIdFromScript(script);
}

// Story fights (Gym Leaders, trainerbattle 1/2/3/9) would light up but then never start a rematch,
// since only the modes below are redirected in BattleSetup_ConfigureTrainerBattle
static bool8 IsVsSeekerBattleModeOnMap(u16 trainerId)
{
	const struct EventObjectTemplate* templates = gSaveBlock1->eventObjectTemplates;

	for (u32 i = 0; i < gMapHeader.events->eventObjectCount; ++i)
	{
		const u8* trainerBattle = FindTrainerBattleCommand(templates[i].script);

		if (trainerBattle == NULL || T1_READ_16(trainerBattle + 2) != trainerId)
			continue;

		switch (trainerBattle[1]) {
			case TRAINER_BATTLE_SINGLE:
			case TRAINER_BATTLE_DOUBLE:
			case TRAINER_BATTLE_TWO_OPPONENTS:
			case TRAINER_BATTLE_SINGLE_SCALED:
			case TRAINER_BATTLE_DOUBLE_SCALED:
				return TRUE;
		}
	}

	return FALSE;
}

static bool8 IsTrainerReadyForVsSeekerRematch(u16 trainerId)
{
	return gSpecialVar_LastTalked < ARRAY_COUNT(gSaveBlock1->trainerRematches)
		&& gSaveBlock1->trainerRematches[gSpecialVar_LastTalked]
		&& HasTrainerBeenFought(trainerId)
		&& IsTrainerEligibleForVsSeekerRematch(trainerId);
}

bool8 IsVsSeekerRematchBattle(u16 trainerId)
{
	switch (sTrainerBattleMode) {
		case TRAINER_BATTLE_REMATCH:
		case TRAINER_BATTLE_REMATCH_DOUBLE:
		case TRAINER_BATTLE_REMATCH_TWO_OPPONENTS:
			return IsTrainerEligibleForVsSeekerRematch(trainerId);
	}

	return FALSE;
}

// Called once the trainerbattle args are loaded. Normal scripts bail out on a set trainer flag, so a
// lit-up trainer is switched to its rematch mode and a script that skips that check.
const u8* TryGetVsSeekerRematchScript(const u8* normalScript)
{
	if (gApproachingTrainerId != 0 || !IsTrainerReadyForVsSeekerRematch(gTrainerBattleOpponent_A))
		return normalScript;

	switch (sTrainerBattleMode) {
		case TRAINER_BATTLE_DOUBLE:
		case TRAINER_BATTLE_DOUBLE_SCALED:
			sTrainerBattleMode = TRAINER_BATTLE_REMATCH_DOUBLE;
			return EventScript_VsSeekerRematchDouble;
		case TRAINER_BATTLE_TWO_OPPONENTS:
			sTrainerBattleMode = TRAINER_BATTLE_REMATCH_TWO_OPPONENTS;
			return EventScript_TryDoTwoOpponentRematchBattle;
		default:
			sTrainerBattleMode = TRAINER_BATTLE_REMATCH;
			return EventScript_VsSeekerRematchSingle;
	}
}

// Hooked at 0x810D164. The return value is stored in trainerRematches[localId], so any non-zero value marks the trainer ready.
u8 VsSeeker_GetNextAvailableRematchTrainer(unusedArg const void* vanillaTable, u16 trainerId, u8* tableIndexOut)
{
	*tableIndexOut = 0;
	return IsTrainerEligibleForVsSeekerRematch(trainerId) && IsVsSeekerBattleModeOnMap(trainerId);
}

// Hooked at 0x810CED0, the body of special 0x3A (IsTrainerReadyForRematch)
bool8 VsSeeker_IsTrainerReadyForRematch(unusedArg const void* vanillaTable, u16 trainerId)
{
	return IsTrainerReadyForVsSeekerRematch(trainerId);
}

static u8 GetMapHeaderMovementType(u8 localId, u8 fallback)
{
	const struct MapEvents* events = gMapHeader.events;

	for (u32 i = 0; i < events->eventObjectCount; ++i)
	{
		if (events->eventObjects[i].localId == localId)
			return events->eventObjects[i].movementType;
	}

	return fallback;
}

// Hooked at 0x810CB90, which runs after every trainer battle. Lighting up a trainer overwrote its
// template movement type with the hand-raise, so it is restored from the map header here.
void VsSeeker_ClearRematchStateAfterBattle(void)
{
	struct EventObjectTemplate* templates = gSaveBlock1->eventObjectTemplates;

	for (u32 i = 0; i < gMapHeader.events->eventObjectCount; ++i)
	{
		u8 localId = templates[i].localId;

		if (localId >= ARRAY_COUNT(gSaveBlock1->trainerRematches)
		|| !gSaveBlock1->trainerRematches[localId]
		|| GetTrainerIdFromScript(templates[i].script) != gTrainerBattleOpponent_A)
			continue;

		u8 movementType = GetMapHeaderMovementType(localId, MOVEMENT_TYPE_FACE_DOWN);
		u8 objId = GetEventObjectIdByLocalIdAndMap(localId, gSaveBlock1->location.mapNum, gSaveBlock1->location.mapGroup);

		gSaveBlock1->trainerRematches[localId] = 0;
		templates[i].movementType = movementType;

		if (objId < EVENT_OBJECTS_COUNT)
		{
			struct EventObject* obj = &gEventObjects[objId];

			if (objId == gSelectedEventObject && obj->facingDirection < ARRAY_COUNT(sFaceDirectionMovementTypes))
				obj->movementType = sFaceDirectionMovementTypes[obj->facingDirection];
			else
				obj->movementType = movementType;
		}
	}
}
