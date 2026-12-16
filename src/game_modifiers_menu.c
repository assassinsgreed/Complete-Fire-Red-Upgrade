#include "defines.h"
#include "../include/bg.h"
#include "../include/event_data.h"
#include "../include/field_weather.h"
#include "../include/gpu_regs.h"
#include "../include/list_menu.h"
#include "../include/menu.h"
#include "../include/money.h"
#include "../include/naming_screen.h"
#include "../include/new_menu_helpers.h"
#include "../include/overworld.h"
#include "../include/palette.h"
#include "../include/pokedex.h"
#include "../include/pokemon_storage_system.h"
#include "../include/scanline_effect.h"
#include "../include/script_menu.h"
#include "../include/sound.h"
#include "../include/string_util.h"
#include "../include/text.h"
#include "../include/window.h"
#include "../include/constants/flags.h"
#include "../include/constants/game_stat.h"
#include "../include/constants/songs.h"
#include "../include/constants/species.h"
#include "../include/constants/vars.h"
#include "../include/gba/io_reg.h"

#include "../include/new/dns.h"
#include "../include/new/frontier.h"
#include "../include/new/pokemon_storage_system.h"
#include "../include/new/trainer_card.h"
#include "../include/new/util.h"

/*
game_modifiers_menu.c
	Full-screen Game Modifiers terminal, opened from any PC's main menu or the house PC in Anthra Town.
	Values are staged while the menu is open and only applied when the player saves on exit.

	Adding a modifier:
		1. Add an unlock flag (FLAG_GAMEMODIFIER_*_UNLOCKED) right after the current last one and repoint
		   FLAG_GAMEMODIFIER_LAST_UNLOCKED at it, then add the flag(s) the modifier turns on. Toggle flags go in
		   gFrontierOverriddenModifierFlags (src/frontier_challenge.c) with NGP_ACTIVE_FLAG_COUNT bumped to match.
		2. Add its name, description and password to strings/game_modifiers_menu.string, and an unlock
		   criteria string if no existing one fits. Declare them in the string block below.
		3. Optionally give it a way to unlock from the menu:
		   - getProgress, a u32 (u32* goal) function, for a countable condition. The locked pane shows
		     "current/goal", and the modifier unlocks once current reaches goal.
		   - isUnlockConditionMet, a bool8 (void) function, for anything else. If both are given, it decides the
		     unlock and getProgress is display only.
		   - requiresChampion = TRUE when the game must also be cleared (e.g. "4/4 Trainer Houses").
		   - getMissingTypes, a u32 (void) bitmask over sPokemonTypes, draws those types' icons after the unlock
		     criteria's last line instead of a "current/goal" count.
		   Leave both out if a story script sets the unlock flag itself.
		4. Add an entry to sGameModifiers. The list shows entries in table order.
*/

#define GAME_MODIFIER_MAX 32 //Size of the staged-value buffer in the menu struct
#define GAME_MODIFIER_COUNT NELEMS(sGameModifiers)
#define GAME_MODIFIER_FONT 2

#define EXP_RATE_UNLOCK_DAILY_EXP 1000000
#define MONEY_RATE_UNLOCK_MONEY   500000
#define RETRO_SPLIT_CATCHES_PER_TYPE 10
#define POKEMON_TYPE_COUNT 18 //Every type but ???, the length of sPokemonTypes

#define LIST_VISIBLE_ROWS 5
#define LIST_ROW_HEIGHT 16

#define PANE_BAR_HEIGHT 3
#define PANE_TEXT_TOP 5
#define PANE_LINE_HEIGHT 14
#define PANE_LINE_COUNT 4

#define VALUE_COLUMN_CENTER 190
#define VALUE_LEFT_ARROW_X 154
#define VALUE_RIGHT_ARROW_X 222

#define SE_SAVE 0x30

//VAR_EXP_RATE / VAR_MONEY_RATE values. 0 must stay the default so a fresh save earns at 1x.
enum
{
	REWARD_RATE_NORMAL,
	REWARD_RATE_DOUBLE,
	REWARD_RATE_HALF,
	REWARD_RATE_COUNT,
};

enum
{
	MENU_STATE_LIST,
	MENU_STATE_SAVE_PROMPT,
};

enum
{
	PASSWORD_RESULT_NONE,
	PASSWORD_RESULT_CORRECT,
	PASSWORD_RESULT_INCORRECT,
};


//Buttons are only read once per frame, so a frame that renders too much text can swallow a quick tap. After a
//cursor move the title and pane are redrawn one piece per frame, after that frame's input has been handled.
enum
{
	REDRAW_NONE,
	REDRAW_TITLE,
	REDRAW_DESCRIPTION,
	REDRAW_FOOTER,
};

enum
{
	SAVE_PROMPT_SAVE,
	SAVE_PROMPT_DISCARD,
	SAVE_PROMPT_OPTION_COUNT,
};

enum
{
	WIN_TITLE,
	WIN_LIST,
	WIN_DESCRIPTION,
	WINDOW_COUNT,
};

// Palette 15 indices. 1-9 match the standard text colours so [BLUE]/[GREEN]/[RED] codes and keypad icons render as usual.
enum
{
	COLOUR_WHITE = 1,
	COLOUR_DARK_GREY = 2,
	COLOUR_LIGHT_GREY = 3,
	COLOUR_RED = 4,
	COLOUR_LIGHT_RED = 5,
	COLOUR_GREEN = 6,
	COLOUR_LIGHT_GREEN = 7,
	COLOUR_BLUE = 8,
	COLOUR_LIGHT_BLUE = 9,
	COLOUR_LOCKED = 10,
	COLOUR_BAND = 11,
	COLOUR_BAND_SHADOW = 12,
	COLOUR_LIST_BG = 13,
	COLOUR_HIGHLIGHT = 14,
	COLOUR_PANE_BG = 15,
};

struct GameModifier
{
	const u8* name;
	const u8* description;
	const u8* unlockCriteria;
	const u8* password;
	const u8* const* valueNames;
	u16 unlockFlag;
	u16 flags[3]; // On/off modifiers: flags[0] is the one read back; all are set or cleared together
	u8 valueCount;
	bool8 (*isUnlockConditionMet)(void); // Decides the unlock when given; otherwise getProgress reaching its goal does
	bool8 requiresChampion; // The game must also be cleared before the modifier unlocks
	u32 (*getProgress)(u32* goal); // Shown as "current/goal" while locked
	u32 (*getMissingTypes)(void); // Bit i = sPokemonTypes[i]; shown as type icons while locked
	u8 (*getValue)(void); // NULL for plain on/off modifiers
	void (*setValue)(u8 value);
};

struct GameModifiersMenu
{
	u8* tilemapPtr;
	u16 scrollArrowPos; // Mirrors scrollOffset; the arrow pair reads it through a u16 pointer
	u8 scrollArrowTaskId;
	u8 cursor;
	u8 scrollOffset;
	u8 state;
	u8 saveCursor;
	u8 passwordResult;
	bool8 returningFromPassword;
	u8 redrawStage; //REDRAW_*: the title and pane redraw one piece per frame after a cursor move
	u8 staged[GAME_MODIFIER_MAX];
	u32 progress[GAME_MODIFIER_MAX]; //Locked modifiers only, counted once on open since some scan every box
	u32 progressGoal[GAME_MODIFIER_MAX];
	u32 missingTypes[GAME_MODIFIER_MAX];
	u8 typeIconSpriteIds[POKEMON_TYPE_COUNT];
	u8 typeIconCount;
};

#define sGameModifiersMenu (*((struct GameModifiersMenu**) 0x203E038)) // Shared with gNewBS, unused outside battle

extern void RunOnResumeMapScript(void);
void __attribute__((long_call)) InitMultichoiceCheckWrap(bool8 ignoreBPress, u8 count, u8 windowId, u8 multichoiceId);

//Menu text
extern const u8 gText_GameModifiersMenu_Title[];
extern const u8 gText_GameModifiersMenu_Locked[];
extern const u8 gText_GameModifiersMenu_LeftArrow[];
extern const u8 gText_GameModifiersMenu_RightArrow[];
extern const u8 gText_GameModifiersMenu_PasswordLabel[];
extern const u8 gText_GameModifiersMenu_HintUnlocked[];
extern const u8 gText_GameModifiersMenu_HintLocked[];
extern const u8 gText_GameModifiersMenu_HintSavePrompt[];
extern const u8 gText_GameModifiersMenu_SavePrompt[];
extern const u8 gText_GameModifiersMenu_SaveAndExit[];
extern const u8 gText_GameModifiersMenu_ExitWithoutSaving[];
extern const u8 gText_GameModifiersMenu_SelectorArrow[];
extern const u8 gText_GameModifiersMenu_PasswordCorrect[];
extern const u8 gText_GameModifiersMenu_PasswordIncorrect[];
extern const u8 gText_GameModifiersMenu_ProgressSeparator[];

//Values
extern const u8 gText_GameModifiersMenu_Off[];
extern const u8 gText_GameModifiersMenu_On[];
extern const u8 gText_GameModifiersMenu_Kulure[];
extern const u8 gText_GameModifiersMenu_AllGens[];
extern const u8 gText_GameModifiersMenu_Sun[];
extern const u8 gText_GameModifiersMenu_Rain[];
extern const u8 gText_GameModifiersMenu_Sandstorm[];
extern const u8 gText_GameModifiersMenu_Hail[];
extern const u8 gText_GameModifiersMenu_Fog[];
extern const u8 gText_GameModifiersMenu_Electric[];
extern const u8 gText_GameModifiersMenu_Grassy[];
extern const u8 gText_GameModifiersMenu_Misty[];
extern const u8 gText_GameModifiersMenu_Psychic[];
extern const u8 gText_GameModifiersMenu_RateNormal[];
extern const u8 gText_GameModifiersMenu_RateDouble[];
extern const u8 gText_GameModifiersMenu_RateHalf[];

//Unlock criteria
extern const u8 gText_GameModifiersMenu_Unlock_AllTrainerHouses[];
extern const u8 gText_GameModifiersMenu_Unlock_CompleteThePokedex[];
extern const u8 gText_GameModifiersMenu_Unlock_DefeatKurtis[];
extern const u8 gText_GameModifiersMenu_Unlock_CatchAllLegendaries[];
extern const u8 gText_GameModifiersMenu_Unlock_ChampionDefense[];
extern const u8 gText_GameModifiersMenu_Unlock_GymLeaderRematches[];
extern const u8 gText_GameModifiersMenu_Unlock_LevelOneHundred[];
extern const u8 gText_GameModifiersMenu_Unlock_AllTMsAndHMs[];
extern const u8 gText_GameModifiersMenu_Unlock_DexNavSearchLevels[];
extern const u8 gText_GameModifiersMenu_Unlock_BattleBondGreninja[];
extern const u8 gText_GameModifiersMenu_Unlock_AllUteyanRuinPuzzles[];
extern const u8 gText_GameModifiersMenu_Unlock_CompleteUltraSpaceEpisode[];
extern const u8 gText_GameModifiersMenu_Unlock_BattleFacilityStreak[];
extern const u8 gText_GameModifiersMenu_Unlock_150IVPokemon[];
extern const u8 gText_GameModifiersMenu_Unlock_SwarmingPokemon[];
extern const u8 gText_GameModifiersMenu_Unlock_AllMegaStones[];
extern const u8 gText_GameModifiersMenu_Unlock_TypeZCrystals[];
extern const u8 gText_GameModifiersMenu_Unlock_HatchEggs[];
extern const u8 gText_GameModifiersMenu_Unlock_DailyExp[];
extern const u8 gText_GameModifiersMenu_Unlock_HoldMoney[];
extern const u8 gText_GameModifiersMenu_Unlock_TenOfEachType[];

//Per-modifier text: name, description, password
extern const u8 gText_GameModifiersMenu_Name_RandomizerSpecies[], gText_GameModifiersMenu_Desc_RandomizerSpecies[], gText_GameModifiers_RandomizerSpecies_Password[];
extern const u8 gText_GameModifiersMenu_Name_RandomizerMovesets[], gText_GameModifiersMenu_Desc_RandomizerMovesets[], gText_GameModifiers_RandomizerMovesets_Password[];
extern const u8 gText_GameModifiersMenu_Name_RandomizerAbilities[], gText_GameModifiersMenu_Desc_RandomizerAbilities[], gText_GameModifiers_RandomizerAbilities_Password[];
extern const u8 gText_GameModifiersMenu_Name_InverseBattles[], gText_GameModifiersMenu_Desc_InverseBattles[], gText_GameModifiers_InverseBattles_Password[];
extern const u8 gText_GameModifiersMenu_Name_CamomonBattles[], gText_GameModifiersMenu_Desc_CamomonBattles[], gText_GameModifiers_CamomonBattles_Password[];
extern const u8 gText_GameModifiersMenu_Name_DoubleBattles[], gText_GameModifiersMenu_Desc_DoubleBattles[], gText_GameModifiers_DoubleBattles_Password[];
extern const u8 gText_GameModifiersMenu_Name_GuaranteedCaptures[], gText_GameModifiersMenu_Desc_GuaranteedCaptures[], gText_GameModifiers_GuaranteedCaptures_Password[];
extern const u8 gText_GameModifiersMenu_Name_CatchTrainerPokemon[], gText_GameModifiersMenu_Desc_CatchTrainerPokemon[], gText_GameModifiers_CatchTrainerPokemon_Password[];
extern const u8 gText_GameModifiersMenu_Name_ScaleWildPokemon[], gText_GameModifiersMenu_Desc_ScaleWildPokemon[], gText_GameModifiers_ScaleWildPokemon_Password[];
extern const u8 gText_GameModifiersMenu_Name_ScaleTrainerPokemon[], gText_GameModifiersMenu_Desc_ScaleTrainerPokemon[], gText_GameModifiers_ScaleTrainerPokemon_Password[];
extern const u8 gText_GameModifiersMenu_Name_HiddenAbilities[], gText_GameModifiersMenu_Desc_HiddenAbilities[], gText_GameModifiers_HiddenAbilities_Password[];
extern const u8 gText_GameModifiersMenu_Name_Shinies[], gText_GameModifiersMenu_Desc_Shinies[], gText_GameModifiers_Shinies_Password[];
extern const u8 gText_GameModifiersMenu_Name_MoveReminderAllMoves[], gText_GameModifiersMenu_Desc_MoveReminderAllMoves[], gText_GameModifiers_MoveReminderAllMoves_Password[];
extern const u8 gText_GameModifiersMenu_Name_KeepHeldConsumables[], gText_GameModifiersMenu_Desc_KeepHeldConsumables[], gText_GameModifiers_KeepHeldConsumables_Password[];
extern const u8 gText_GameModifiersMenu_Name_DexNavShowAll[], gText_GameModifiersMenu_Desc_DexNavShowAll[], gText_GameModifiers_DexNavShowAll_Password[];
extern const u8 gText_GameModifiersMenu_Name_InstantBattleWeather[], gText_GameModifiersMenu_Desc_InstantBattleWeather[], gText_GameModifiers_InstantBattleWeather_Password[];
extern const u8 gText_GameModifiersMenu_Name_InstantBattleTerrain[], gText_GameModifiersMenu_Desc_InstantBattleTerrain[], gText_GameModifiers_InstantBattleTerrain_Password[];
extern const u8 gText_GameModifiersMenu_Name_InstantFriendship[], gText_GameModifiersMenu_Desc_InstantFriendship[], gText_GameModifiers_InstantFriendship_Password[];
extern const u8 gText_GameModifiersMenu_Name_PerfectWildIVs[], gText_GameModifiersMenu_Desc_PerfectWildIVs[], gText_GameModifiers_PerfectWildIVs_Password[];
extern const u8 gText_GameModifiersMenu_Name_EVIVViewer[], gText_GameModifiersMenu_Desc_EVIVViewer[], gText_GameModifiers_EVIVViewer_Password[];
extern const u8 gText_GameModifiersMenu_Name_RepeatedMegaEvolution[], gText_GameModifiersMenu_Desc_RepeatedMegaEvolution[], gText_GameModifiers_RepeatedMegaEvolution_Password[];
extern const u8 gText_GameModifiersMenu_Name_UnlimitedZMoves[], gText_GameModifiersMenu_Desc_UnlimitedZMoves[], gText_GameModifiers_UnlimitedZMoves_Password[];
extern const u8 gText_GameModifiersMenu_Name_DivergentToggle[], gText_GameModifiersMenu_Desc_DivergentToggle[], gText_GameModifiers_DivergentToggle_Password[];
extern const u8 gText_GameModifiersMenu_Name_InstantEggHatching[], gText_GameModifiersMenu_Desc_InstantEggHatching[], gText_GameModifiers_InstantEggHatching_Password[];
extern const u8 gText_GameModifiersMenu_Name_ExpRate[], gText_GameModifiersMenu_Desc_ExpRate[], gText_GameModifiers_ExpRate_Password[];
extern const u8 gText_GameModifiersMenu_Name_MoneyRate[], gText_GameModifiersMenu_Desc_MoneyRate[], gText_GameModifiers_MoneyRate_Password[];
extern const u8 gText_GameModifiersMenu_Name_RetroMoveSplit[], gText_GameModifiersMenu_Desc_RetroMoveSplit[], gText_GameModifiers_RetroMoveSplit_Password[];

//Unlock progress and conditions
static u32 CountFlagsSet(const u16* flags, u32 count, u32* goal)
{
	u16 set = 0;

	for (u32 i = 0; i < count; ++i)
	{
		if (FlagGet(flags[i]))
			++set;
	}

	*goal = count;
	return set;
}

static u32 GetCappedVarProgress(u16 var, u16 target, u32* goal)
{
	*goal = target;
	return min(VarGet(var), target);
}

static u32 GetTrainerHouseProgress(u32* goal)
{
	//Can't check the Trainer House rewards because New Game+ hands those items out
	static const u16 sTrainerHouseFlags[] =
	{
		FLAG_TRAINER_HOUSE_HELEO_CITY_CLEARED,
		FLAG_TRAINER_HOUSE_EMRALDIN_QUAY_CLEARED,
		FLAG_TRAINER_HOUSE_LAPLAZ_TOWN_CLEARED,
		FLAG_TRAINER_HOUSE_UTEYA_VILLAGE_CLEARED,
	};

	return CountFlagsSet(sTrainerHouseFlags, NELEMS(sTrainerHouseFlags), goal);
}

static u32 GetCurrentModePokedexProgress(u32* goal)
{
	u16 total;
	u16 caught = CountCaughtInRegionalDex(FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS), &total);
	*goal = total;
	return caught;
}

static bool8 IsEitherModePokedexComplete(void)
{
	//Filling either mode's dex counts, so these stay unlocked across a Standard/Divergent switch
	return IsPokedexComplete();
}

static u32 GetLegendaryProgress(u32* goal)
{
	bool8 divergent = FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS);
	u16 caught = 0;
	const u16 legendaries[] =
	{
		SPECIES_JIRACHI, //Jirachi, Victini, Type: Null and Silvally are the same in both modes
		SPECIES_VICTINI,
		SPECIES_TYPE_NULL,
		SPECIES_SILVALLY,
		divergent ? SPECIES_XERNEAS   : SPECIES_SHAYMIN,
		divergent ? SPECIES_LUGIA     : SPECIES_KYOGRE,
		divergent ? SPECIES_HOOPA     : SPECIES_GROUDON,
		divergent ? SPECIES_HEATRAN   : SPECIES_VOLCANION,
		divergent ? SPECIES_SPECTRIER : SPECIES_GLASTRIER,
		divergent ? SPECIES_GENESECT  : SPECIES_MELTAN,
		divergent ? SPECIES_ZARUDE    : SPECIES_ZERAORA,
		divergent ? SPECIES_TORNADUS  : SPECIES_ARTICUNO_G,
		divergent ? SPECIES_THUNDURUS : SPECIES_ZAPDOS_G,
		divergent ? SPECIES_LANDORUS  : SPECIES_MOLTRES_G,
		//Genesect has no evolution, so Divergent mode fields Monty's Darkrai in Melmetal's place
		divergent ? SPECIES_DARKRAI   : SPECIES_MELMETAL,
		//UBs not in Kulure
	};

	for (u32 i = 0; i < NELEMS(legendaries); ++i)
	{
		if (GetSetPokedexFlag(SpeciesToNationalPokedexNum(legendaries[i]), FLAG_GET_CAUGHT))
			++caught;
	}

	*goal = NELEMS(legendaries);
	return caught;
}

static u32 GetChampionDefenseProgress(u32* goal)
{
	return GetCappedVarProgress(VAR_TITLE_DEFENSE_VICTORIES, 3, goal);
}

static u32 GetGymLeaderRematchProgress(u32* goal)
{
	//Daily flags, so the count resets each day like the condition does
	static const u16 sRematchFlags[] =
	{
		FLAG_GYM_LEADER_REMATCH_TERRENCE,
		FLAG_GYM_LEADER_REMATCH_STELLA,
		FLAG_GYM_LEADER_REMATCH_RAINE,
		FLAG_GYM_LEADER_REMATCH_CHANCE,
		FLAG_GYM_LEADER_REMATCH_CASEY,
		FLAG_GYM_LEADER_REMATCH_ABBY,
		FLAG_GYM_LEADER_REMATCH_IRIS,
		FLAG_GYM_LEADER_REMATCH_DENNIS_AND_DEE,
	};

	return CountFlagsSet(sRematchFlags, NELEMS(sRematchFlags), goal);
}

static u16 GetBoxMonLevel(struct BoxPokemon* mon)
{
	return GetLevelFromBoxMonExp(mon);
}

static u16 GetBoxMonIVTotal(struct BoxPokemon* mon)
{
	return GetBoxMonData(mon, MON_DATA_HP_IV, NULL)
		 + GetBoxMonData(mon, MON_DATA_ATK_IV, NULL)
		 + GetBoxMonData(mon, MON_DATA_DEF_IV, NULL)
		 + GetBoxMonData(mon, MON_DATA_SPEED_IV, NULL)
		 + GetBoxMonData(mon, MON_DATA_SPATK_IV, NULL)
		 + GetBoxMonData(mon, MON_DATA_SPDEF_IV, NULL);
}

//Best value of getStat across the party and every box, stopping early once it reaches goal
static u16 GetBestOwnedPokemonStat(u16 (*getStat)(struct BoxPokemon*), u16 goal)
{
	u16 best = 0;

	for (u32 i = 0; i < PARTY_SIZE && best < goal; ++i)
	{
		if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL) != SPECIES_NONE)
			best = max(best, getStat((struct BoxPokemon*) &gPlayerParty[i]));
	}

	for (u32 box = 0; box < TOTAL_BOXES_COUNT && best < goal; ++box)
	{
		for (u32 pos = 0; pos < IN_BOX_COUNT && best < goal; ++pos)
		{
			if (GetBoxMonDataAt(box, pos, MON_DATA_SPECIES) != SPECIES_NONE)
				best = max(best, getStat(GetBoxedMonPtr(box, pos)));
		}
	}

	return min(best, goal);
}

static u32 GetHighestOwnedLevelProgress(u32* goal)
{
	*goal = MAX_LEVEL;
	return GetBestOwnedPokemonStat(GetBoxMonLevel, *goal);
}

static u32 GetTMAndHMProgress(u32* goal)
{
	u16 total;
	u16 obtained = CountTMsAndHMsObtained(&total);
	*goal = total;
	return obtained;
}

static u32 GetDexNavSearchLevelProgress(u32* goal)
{
	return GetCappedVarProgress(VAR_DEX_NAV_LEVEL_25_PLUS, 3, goal);
}

static u32 GetUteyanRuinsProgress(u32* goal)
{
	static const u16 sChamberFlags[] =
	{
		FLAG_UTEYAN_RUINS_TOP_CHAMBER_SOLVED,
		FLAG_UTEYAN_RUINS_MIDDLE_CHAMBER_SOLVED,
		FLAG_UTEYAN_RUINS_LEFT_CHAMBER_SOLVED,
		FLAG_UTEYAN_RUINS_RIGHT_CHAMBER_SOLVED,
		FLAG_UTEYAN_RUINS_BOTTOM_CHAMBER_SOLVED,
	};

	return CountFlagsSet(sChamberFlags, NELEMS(sChamberFlags), goal);
}

static u32 GetFrontierStreakProgress(u32* goal)
{
	u16 best = 0;

	//Any facility, either format
	for (u32 facility = 0; facility < NUM_BATTLE_FACILITIES; ++facility)
	{
		for (u32 format = 0; format < NUM_FRONTIER_FORMATS; ++format)
			best = max(best, GetFrontierStreak(facility, format, MAX_STREAK));
	}

	*goal = 20;
	return min(best, *goal);
}

static u32 GetBestOwnedIVTotalProgress(u32* goal)
{
	*goal = 150;
	return GetBestOwnedPokemonStat(GetBoxMonIVTotal, *goal);
}

static u32 GetSwarmProgress(u32* goal)
{
	return GetCappedVarProgress(VAR_SWARM_POKEMON_SHOWN, 5, goal);
}

static u32 GetMegaStoneProgress(u32* goal)
{
	u16 total;
	u16 obtained = CountMegaStonesObtainedForCurrentMode(&total); //Bag, party or box
	*goal = total;
	return obtained;
}

static u32 GetTypeZCrystalProgress(u32* goal)
{
	*goal = ZCRYSTAL_COUNT;
	return CountTypeZCrystalsObtained();
}

static u32 GetHatchedEggProgress(u32* goal)
{
	*goal = 30;
	return min(GetGameStat(GAME_STAT_HATCHED_EGGS), *goal);
}

static u32 GetDailyExpProgress(u32* goal)
{
	*goal = EXP_RATE_UNLOCK_DAILY_EXP;
	return min(GetGameStat(GAME_STAT_EXP_EARNED_TODAY), *goal);
}

static u32 GetMoneyHeldProgress(u32* goal)
{
	*goal = MONEY_RATE_UNLOCK_MONEY;
	return min(GetMoney(&gSaveBlock1->money), *goal);
}

static const u8 sPokemonTypes[POKEMON_TYPE_COUNT] =
{
	TYPE_NORMAL, TYPE_FIGHTING, TYPE_FLYING, TYPE_POISON, TYPE_GROUND, TYPE_ROCK, TYPE_BUG, TYPE_GHOST, TYPE_STEEL,
	TYPE_FIRE, TYPE_WATER, TYPE_GRASS, TYPE_ELECTRIC, TYPE_PSYCHIC, TYPE_ICE, TYPE_DRAGON, TYPE_DARK, TYPE_FAIRY,
};

//Bit i is set while fewer than RETRO_SPLIT_CATCHES_PER_TYPE of sPokemonTypes[i] are caught in that mode's dex
static u32 GetTypesShortOfCatchGoal(bool8 divergent)
{
	u8 caughtOfType[NUMBER_OF_MON_TYPES] = {0};
	u16 count;
	const u16* speciesTable = GetRegionalDexSpeciesTable(divergent, &count);
	u32 missing = 0;

	for (u32 i = 0; i < count; ++i)
	{
		u16 species = speciesTable[i];
		u8 type1 = gBaseStats[species].type1;
		u8 type2 = gBaseStats[species].type2;

		if (!GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_GET_CAUGHT))
			continue;

		if (type1 < NUMBER_OF_MON_TYPES)
			++caughtOfType[type1];
		if (type2 != type1 && type2 < NUMBER_OF_MON_TYPES)
			++caughtOfType[type2];
	}

	for (u32 i = 0; i < NELEMS(sPokemonTypes); ++i)
	{
		if (caughtOfType[sPokemonTypes[i]] < RETRO_SPLIT_CATCHES_PER_TYPE)
			missing |= 1 << i;
	}

	return missing;
}

static u32 GetTypesShortOfCatchGoalInCurrentMode(void)
{
	return GetTypesShortOfCatchGoal(FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS));
}

static bool8 IsCaughtPerTypeGoalMetInEitherMode(void)
{
	return GetTypesShortOfCatchGoal(FALSE) == 0
		|| GetTypesShortOfCatchGoal(TRUE) == 0;
}

//Also checked where the EXP or money is earned, since neither total stays put until the next PC visit
void TryUnlockExpRateModifier(void)
{
	u32 goal;

	if (GetDailyExpProgress(&goal) >= goal)
		FlagSet(FLAG_GAMEMODIFIER_EXP_RATE_UNLOCKED);
}

void TryUnlockMoneyRateModifier(void)
{
	u32 goal;

	if (GetMoneyHeldProgress(&goal) >= goal)
		FlagSet(FLAG_GAMEMODIFIER_MONEY_RATE_UNLOCKED);
}

//Custom values
static u8 GetRandomizerSpeciesValue(void);
static void SetRandomizerSpeciesValue(u8 value);
static u8 GetInstantBattleWeatherValue(void);
static void SetInstantBattleWeatherValue(u8 value);
static u8 GetInstantBattleTerrainValue(void);
static void SetInstantBattleTerrainValue(u8 value);
static void SetInstantFriendshipValue(u8 value);
static u8 GetExpRateValue(void);
static void SetExpRateValue(u8 value);
static u8 GetMoneyRateValue(void);
static void SetMoneyRateValue(u8 value);

static const u8* const sValues_OffOn[] = {gText_GameModifiersMenu_Off, gText_GameModifiersMenu_On};

static const u8* const sValues_RandomizerSpecies[] =
{
	gText_GameModifiersMenu_Off,
	gText_GameModifiersMenu_Kulure,
	gText_GameModifiersMenu_AllGens,
};

// Index matches VAR_INSTANT_BATTLE_WEATHER, with 0 meaning off
static const u8* const sValues_InstantBattleWeather[] =
{
	gText_GameModifiersMenu_Off,
	gText_GameModifiersMenu_Sun,
	gText_GameModifiersMenu_Rain,
	gText_GameModifiersMenu_Sandstorm,
	gText_GameModifiersMenu_Hail,
	gText_GameModifiersMenu_Fog,
};

// Index matches VAR_INSTANT_BATTLE_TERRAIN, with 0 meaning off
static const u8* const sValues_InstantBattleTerrain[] =
{
	gText_GameModifiersMenu_Off,
	gText_GameModifiersMenu_Electric,
	gText_GameModifiersMenu_Grassy,
	gText_GameModifiersMenu_Misty,
	gText_GameModifiersMenu_Psychic,
};

//Index matches REWARD_RATE_*. 1x is index 0 so it shows uncoloured as the default, and left/right
//wrap so 0.5x sits to its left and 2x to its right.
static const u8* const sValues_RewardRate[REWARD_RATE_COUNT] =
{
	[REWARD_RATE_NORMAL] = gText_GameModifiersMenu_RateNormal,
	[REWARD_RATE_DOUBLE] = gText_GameModifiersMenu_RateDouble,
	[REWARD_RATE_HALF] = gText_GameModifiersMenu_RateHalf,
};

#define ON_OFF_MODIFIER .valueNames = sValues_OffOn, .valueCount = NELEMS(sValues_OffOn)

/*
Story events borrow some of these flags temporarily (trainer houses set FLAG_INVERSE, the Route 11 partner sets
FLAG_DOUBLE_WILD_BATTLE, scaled battles set FLAG_SCALE_TRAINER_LEVELS). Where that happens, flags[0] is the flag
only this modifier sets, so the menu never reports a borrowed flag as the modifier being on.
*/
static const struct GameModifier sGameModifiers[] =
{
	{
		.name = gText_GameModifiersMenu_Name_RandomizerSpecies,
		.description = gText_GameModifiersMenu_Desc_RandomizerSpecies,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CompleteThePokedex,
		.password = gText_GameModifiers_RandomizerSpecies_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_RANDOMIZERSPECIES_UNLOCKED,
		.isUnlockConditionMet = IsEitherModePokedexComplete,
		.getProgress = GetCurrentModePokedexProgress,
		.valueNames = sValues_RandomizerSpecies,
		.valueCount = NELEMS(sValues_RandomizerSpecies),
		.getValue = GetRandomizerSpeciesValue,
		.setValue = SetRandomizerSpeciesValue,
	},
	{
		.name = gText_GameModifiersMenu_Name_RandomizerMovesets,
		.description = gText_GameModifiersMenu_Desc_RandomizerMovesets,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CompleteThePokedex,
		.password = gText_GameModifiers_RandomizerMovesets_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_RANDOMIZERMOVESETS_UNLOCKED,
		.isUnlockConditionMet = IsEitherModePokedexComplete,
		.getProgress = GetCurrentModePokedexProgress,
		.flags = {FLAG_POKEMON_LEARNSET_RANDOMIZER},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_RandomizerAbilities,
		.description = gText_GameModifiersMenu_Desc_RandomizerAbilities,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CompleteThePokedex,
		.password = gText_GameModifiers_RandomizerAbilities_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_RANDOMIZERABILITIES_UNLOCKED,
		.isUnlockConditionMet = IsEitherModePokedexComplete,
		.getProgress = GetCurrentModePokedexProgress,
		.flags = {FLAG_ABILITY_RANDOMIZER},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_InverseBattles,
		.description = gText_GameModifiersMenu_Desc_InverseBattles,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_AllTrainerHouses,
		.password = gText_GameModifiers_InverseBattles_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_INVERSEBATTLES_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetTrainerHouseProgress,
		.flags = {FLAG_DO_NOT_DISABLE_INVERSE_BATTLES, FLAG_INVERSE},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_CamomonBattles,
		.description = gText_GameModifiersMenu_Desc_CamomonBattles,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_AllTrainerHouses,
		.password = gText_GameModifiers_CamomonBattles_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_CAMOMONBATTLES_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetTrainerHouseProgress,
		.flags = {FLAG_DO_NOT_DISABLE_CAMOMON_BATTLES, FLAG_CAMOMONS_BATTLE},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_DoubleBattles,
		.description = gText_GameModifiersMenu_Desc_DoubleBattles,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_AllTrainerHouses,
		.password = gText_GameModifiers_DoubleBattles_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_DOUBLEBATTLES_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetTrainerHouseProgress,
		.flags = {FLAG_DOUBLE_WILD_BATTLES_MODIFIER_ACTIVE, FLAG_DOUBLE_BATTLE, FLAG_DOUBLE_WILD_BATTLE},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_GuaranteedCaptures,
		.description = gText_GameModifiersMenu_Desc_GuaranteedCaptures,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CompleteThePokedex,
		.password = gText_GameModifiers_GuaranteedCaptures_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_GUARANTEEDCAPTURES_UNLOCKED,
		.isUnlockConditionMet = IsEitherModePokedexComplete,
		.getProgress = GetCurrentModePokedexProgress,
		.flags = {FLAG_ALWAYS_CATCHABLE},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_CatchTrainerPokemon,
		.description = gText_GameModifiersMenu_Desc_CatchTrainerPokemon,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_DefeatKurtis,
		.password = gText_GameModifiers_CatchTrainerPokemon_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_CATCHTRAINERPOKEMON_UNLOCKED, //Set by Kurtis' postgame script
		.flags = {FLAG_CATCH_TRAINERS_POKEMON},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_ScaleWildPokemon,
		.description = gText_GameModifiersMenu_Desc_ScaleWildPokemon,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CatchAllLegendaries,
		.password = gText_GameModifiers_ScaleWildPokemon_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_SCALEWILDPOKEMON_UNLOCKED,
		.getProgress = GetLegendaryProgress,
		.flags = {FLAG_SCALE_WILD_POKEMON_LEVELS},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_ScaleTrainerPokemon,
		.description = gText_GameModifiersMenu_Desc_ScaleTrainerPokemon,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_ChampionDefense,
		.password = gText_GameModifiers_ScaleTrainerPokemon_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_SCALETRAINERPOKEMON_UNLOCKED,
		.getProgress = GetChampionDefenseProgress,
		.flags = {FLAG_SCALING_TRAINERS_MODIFIER_ACTIVE, FLAG_SCALE_TRAINER_LEVELS},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_HiddenAbilities,
		.description = gText_GameModifiersMenu_Desc_HiddenAbilities,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_GymLeaderRematches,
		.password = gText_GameModifiers_HiddenAbilities_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_HIDDENABILITIES_UNLOCKED, //Also set by GymLeaderRematch_HandleAllCleared
		.getProgress = GetGymLeaderRematchProgress,
		.flags = {FLAG_HIDDEN_ABILITY},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_Shinies,
		.description = gText_GameModifiersMenu_Desc_Shinies,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CompleteThePokedex,
		.password = gText_GameModifiers_Shinies_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_SHINIES_UNLOCKED,
		.isUnlockConditionMet = IsEitherModePokedexComplete,
		.getProgress = GetCurrentModePokedexProgress,
		.flags = {FLAG_SHINY_GAME_MODIFIER_ON, FLAG_SHINY_CREATION},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_MoveReminderAllMoves,
		.description = gText_GameModifiersMenu_Desc_MoveReminderAllMoves,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_LevelOneHundred,
		.password = gText_GameModifiers_MoveReminderAllMoves_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_MOVEREMINDERALLMOVES_UNLOCKED,
		.getProgress = GetHighestOwnedLevelProgress,
		.flags = {FLAG_MOVE_RELEARNER_IGNORE_LEVEL},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_KeepHeldConsumables,
		.description = gText_GameModifiersMenu_Desc_KeepHeldConsumables,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_AllTMsAndHMs,
		.password = gText_GameModifiers_KeepHeldConsumables_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_KEEPHELDCONSUMABLES_UNLOCKED,
		.getProgress = GetTMAndHMProgress,
		.flags = {FLAG_KEEP_CONSUMABLE_ITEMS},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_DexNavShowAll,
		.description = gText_GameModifiersMenu_Desc_DexNavShowAll,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_DexNavSearchLevels,
		.password = gText_GameModifiers_DexNavShowAll_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_DEXNAVSHOWALL_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetDexNavSearchLevelProgress,
		.flags = {FLAG_DEXNAV_SHOW_ALL_SPECIES},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_InstantBattleWeather,
		.description = gText_GameModifiersMenu_Desc_InstantBattleWeather,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_BattleBondGreninja,
		.password = gText_GameModifiers_InstantBattleWeather_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_INSTANTBATTLEWEATHER_UNLOCKED, //Set by Selene's Battle Bond event
		.valueNames = sValues_InstantBattleWeather,
		.valueCount = NELEMS(sValues_InstantBattleWeather),
		.getValue = GetInstantBattleWeatherValue,
		.setValue = SetInstantBattleWeatherValue,
	},
	{
		.name = gText_GameModifiersMenu_Name_InstantBattleTerrain,
		.description = gText_GameModifiersMenu_Desc_InstantBattleTerrain,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_AllUteyanRuinPuzzles,
		.password = gText_GameModifiers_InstantBattleTerrain_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_INSTANTBATTLETERRAIN_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetUteyanRuinsProgress,
		.valueNames = sValues_InstantBattleTerrain,
		.valueCount = NELEMS(sValues_InstantBattleTerrain),
		.getValue = GetInstantBattleTerrainValue,
		.setValue = SetInstantBattleTerrainValue,
	},
	{
		.name = gText_GameModifiersMenu_Name_InstantFriendship,
		.description = gText_GameModifiersMenu_Desc_InstantFriendship,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_CompleteUltraSpaceEpisode,
		.password = gText_GameModifiers_InstantFriendship_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_INSTANTFRIENDSHIP_UNLOCKED, //Set at the end of the Ultra Space episode
		.flags = {FLAG_INSTANT_FRIENDSHIP},
		ON_OFF_MODIFIER,
		.setValue = SetInstantFriendshipValue,
	},
	{
		.name = gText_GameModifiersMenu_Name_PerfectWildIVs,
		.description = gText_GameModifiersMenu_Desc_PerfectWildIVs,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_BattleFacilityStreak,
		.password = gText_GameModifiers_PerfectWildIVs_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_PERFECT_WILD_IVS_UNLOCKED,
		.getProgress = GetFrontierStreakProgress,
		.flags = {FLAG_PERFECT_WILD_IVS},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_EVIVViewer,
		.description = gText_GameModifiersMenu_Desc_EVIVViewer,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_150IVPokemon,
		.password = gText_GameModifiers_EVIVViewer_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_EV_IV_VIEWER_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetBestOwnedIVTotalProgress,
		.flags = {FLAG_ENABLE_EV_IV_VIEWER},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_RepeatedMegaEvolution,
		.description = gText_GameModifiersMenu_Desc_RepeatedMegaEvolution,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_AllMegaStones,
		.password = gText_GameModifiers_RepeatedMegaEvolution_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_REPEATED_MEGA_EVOLUTION_UNLOCKED,
		.getProgress = GetMegaStoneProgress,
		.flags = {FLAG_REPEATED_MEGA_EVOLUTION},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_UnlimitedZMoves,
		.description = gText_GameModifiersMenu_Desc_UnlimitedZMoves,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_TypeZCrystals,
		.password = gText_GameModifiers_UnlimitedZMoves_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_UNLIMITED_Z_MOVES_UNLOCKED,
		.getProgress = GetTypeZCrystalProgress,
		.flags = {FLAG_UNLIMITED_Z_MOVES},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_DivergentToggle,
		.description = gText_GameModifiersMenu_Desc_DivergentToggle,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_SwarmingPokemon,
		.password = gText_GameModifiers_DivergentToggle_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_DIVERGENT_TOGGLE_UNLOCKED,
		.requiresChampion = TRUE,
		.getProgress = GetSwarmProgress,
		.flags = {FLAG_DIVERGENT_WILD_ENCOUNTERS_OPTION_SHOWN},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_InstantEggHatching,
		.description = gText_GameModifiersMenu_Desc_InstantEggHatching,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_HatchEggs,
		.password = gText_GameModifiers_InstantEggHatching_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_INSTANT_EGG_HATCHING_UNLOCKED,
		.getProgress = GetHatchedEggProgress,
		.flags = {FLAG_INSTANT_EGG_HATCHING},
		ON_OFF_MODIFIER,
	},
	{
		.name = gText_GameModifiersMenu_Name_ExpRate,
		.description = gText_GameModifiersMenu_Desc_ExpRate,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_DailyExp,
		.password = gText_GameModifiers_ExpRate_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_EXP_RATE_UNLOCKED,
		.getProgress = GetDailyExpProgress,
		.valueNames = sValues_RewardRate,
		.valueCount = NELEMS(sValues_RewardRate),
		.getValue = GetExpRateValue,
		.setValue = SetExpRateValue,
	},
	{
		.name = gText_GameModifiersMenu_Name_MoneyRate,
		.description = gText_GameModifiersMenu_Desc_MoneyRate,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_HoldMoney,
		.password = gText_GameModifiers_MoneyRate_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_MONEY_RATE_UNLOCKED,
		.getProgress = GetMoneyHeldProgress,
		.valueNames = sValues_RewardRate,
		.valueCount = NELEMS(sValues_RewardRate),
		.getValue = GetMoneyRateValue,
		.setValue = SetMoneyRateValue,
	},
	{
		.name = gText_GameModifiersMenu_Name_RetroMoveSplit,
		.description = gText_GameModifiersMenu_Desc_RetroMoveSplit,
		.unlockCriteria = gText_GameModifiersMenu_Unlock_TenOfEachType,
		.password = gText_GameModifiers_RetroMoveSplit_Password,
		.unlockFlag = FLAG_GAMEMODIFIER_RETRO_MOVE_SPLIT_UNLOCKED,
		.isUnlockConditionMet = IsCaughtPerTypeGoalMetInEitherMode,
		.getMissingTypes = GetTypesShortOfCatchGoalInCurrentMode,
		.flags = {FLAG_RETRO_MOVE_SPLIT},
		ON_OFF_MODIFIER,
	},
};

typedef char sGameModifiersFitInStagedBuffer[(NELEMS(sGameModifiers) <= GAME_MODIFIER_MAX) ? 1 : -1];

static const struct WindowTemplate sGameModifiersMenuWinTemplates[WINDOW_COUNT + 1] __attribute__((aligned(4))) =
{
	[WIN_TITLE] =
	{
		.bg = 0,
		.tilemapLeft = 0,
		.tilemapTop = 0,
		.width = 30,
		.height = 2,
		.paletteNum = 15,
		.baseBlock = 1,
	},
	[WIN_LIST] =
	{
		.bg = 0,
		.tilemapLeft = 0,
		.tilemapTop = 2,
		.width = 30,
		.height = 10,
		.paletteNum = 15,
		.baseBlock = 1 + 30 * 2,
	},
	[WIN_DESCRIPTION] =
	{
		.bg = 0,
		.tilemapLeft = 0,
		.tilemapTop = 12,
		.width = 30,
		.height = 8,
		.paletteNum = 15,
		.baseBlock = 1 + 30 * (2 + 10),
	},
	DUMMY_WIN_TEMPLATE,
};

static const struct BgTemplate sGameModifiersMenuBgTemplates[] =
{
	{
		.bg = 0,
		.charBaseIndex = 0,
		.mapBaseIndex = 31,
		.screenSize = 0,
		.paletteMode = 0,
		.priority = 0,
		.baseTile = 0,
	},
};

static const u16 sGameModifiersMenuPal[16] =
{
	[0] = RGB(0, 0, 0),
	[COLOUR_WHITE] = RGB(31, 31, 31),
	[COLOUR_DARK_GREY] = RGB(12, 12, 12),
	[COLOUR_LIGHT_GREY] = RGB(25, 25, 24),
	[COLOUR_RED] = RGB(28, 3, 3),
	[COLOUR_LIGHT_RED] = RGB(31, 20, 20),
	[COLOUR_GREEN] = RGB(3, 18, 4),
	[COLOUR_LIGHT_GREEN] = RGB(17, 27, 17),
	[COLOUR_BLUE] = RGB(6, 10, 26),
	[COLOUR_LIGHT_BLUE] = RGB(18, 22, 30),
	[COLOUR_LOCKED] = RGB(18, 18, 18),
	[COLOUR_BAND] = RGB(13, 7, 19),
	[COLOUR_BAND_SHADOW] = RGB(7, 3, 11),
	[COLOUR_LIST_BG] = RGB(31, 31, 31),
	[COLOUR_HIGHLIGHT] = RGB(26, 23, 31),
	[COLOUR_PANE_BG] = RGB(29, 28, 30),
};

static const u16 sGameModifiersMenuBackdrop = RGB(13, 7, 19);

// Text colour arrays are {background, foreground, shadow}
static const u8 sTitleColour[] = {COLOUR_BAND, COLOUR_WHITE, COLOUR_BAND_SHADOW};
static const u8 sPaneColour[] = {COLOUR_PANE_BG, COLOUR_DARK_GREY, COLOUR_LIGHT_GREY};

//This file's functions
static u8 GetLiveValue(u8 modifierId);
static void SetLiveValue(u8 modifierId, u8 value);
static bool8 IsModifierUnlocked(u8 modifierId);
static bool8 HasStagedChanges(void);
static void ApplyStagedChanges(void);
static void UnlockCompletedGameModifiers(void);
static void MigrateCamomonUnlockFlag(void);
static u8 CountLines(const u8* str);
static void PrintTitle(void);
static void PrintList(void);
static void PrintPaneLine(u8 line, const u8* str);
static void ClearPane(void);
static void PrintDescription(void);
static void PrintSavePrompt(void);
static void RedrawMenu(void);
static void CreateScrollArrows(void);
static void DestroyScrollArrows(void);
static void MoveCursor(s8 delta);
static void Task_GameModifiersMenu_FadeIn(u8 taskId);
static void Task_GameModifiersMenu_HandleInput(u8 taskId);
static void Task_GameModifiersMenu_FadeOutToField(u8 taskId);
static void Task_GameModifiersMenu_FadeOutToPassword(u8 taskId);
static void CB2_GameModifiersMenu_ReturnFromPassword(void);
static void CheckEnteredPassword(void);
static void FreeMenuGraphics(void);
static void MainCB2_GameModifiersMenu(void);
static void VBlankCB_GameModifiersMenu(void);
static void ClearTasksAndGraphicalStructs(void);
static void ClearVramOamPlttRegs(void);
static void CB2_GameModifiersMenu(void);
static void Task_OpenGameModifiersMenu(u8 taskId);

//Modifier values
static void SetFlagFromValue(u16 flag, u8 value)
{
	if (value)
		FlagSet(flag);
	else
		FlagClear(flag);
}

static u8 GetRandomizerSpeciesValue(void)
{
	if (!FlagGet(FLAG_POKEMON_RANDOMIZER))
		return 0;

	return FlagGet(FLAG_POKEMON_RANDOMIZER_KULURE_ONLY) ? 1 : 2;
}

static void SetRandomizerSpeciesValue(u8 value)
{
	SetFlagFromValue(FLAG_POKEMON_RANDOMIZER, value != 0);
	SetFlagFromValue(FLAG_POKEMON_RANDOMIZER_KULURE_ONLY, value == 1);

	if (value != 0)
		FlagClear(FLAG_BATTLE_FACILITY); //The battle facility flag disables the randomizer, so a stale one would mask it
}

static u8 GetInstantBattleWeatherValue(void)
{
	u16 value = VarGet(VAR_INSTANT_BATTLE_WEATHER);
	return (value < NELEMS(sValues_InstantBattleWeather)) ? value : 0;
}

static void SetInstantBattleWeatherValue(u8 value)
{
	VarSet(VAR_INSTANT_BATTLE_WEATHER, value);
}

static u8 GetInstantBattleTerrainValue(void)
{
	u16 value = VarGet(VAR_INSTANT_BATTLE_TERRAIN);
	return (value < NELEMS(sValues_InstantBattleTerrain)) ? value : 0;
}

static void SetInstantBattleTerrainValue(u8 value)
{
	VarSet(VAR_INSTANT_BATTLE_TERRAIN, value);
}

static void SetInstantFriendshipValue(u8 value)
{
	SetFlagFromValue(FLAG_INSTANT_FRIENDSHIP, value);

	if (value)
		RunOnResumeMapScript(); //Max out the current party now instead of waiting for the next map load
}

static u8 GetRewardRateValue(u16 var)
{
	u16 value = VarGet(var);
	return (value < REWARD_RATE_COUNT) ? value : REWARD_RATE_NORMAL;
}

static u8 GetExpRateValue(void)
{
	return GetRewardRateValue(VAR_EXP_RATE);
}

static void SetExpRateValue(u8 value)
{
	VarSet(VAR_EXP_RATE, value);
}

static u8 GetMoneyRateValue(void)
{
	return GetRewardRateValue(VAR_MONEY_RATE);
}

static void SetMoneyRateValue(u8 value)
{
	VarSet(VAR_MONEY_RATE, value);
}

static u32 ApplyRewardRate(u16 var, u32 amount)
{
	switch (GetRewardRateValue(var))
	{
		case REWARD_RATE_DOUBLE:
			return (amount > 0xFFFFFFFF / 2) ? 0xFFFFFFFF : amount * 2;
		case REWARD_RATE_HALF:
			return amount / 2;
		default:
			return amount;
	}
}

u32 ApplyBattleExpRate(u32 exp)
{
	return ApplyRewardRate(VAR_EXP_RATE, exp);
}

u32 ApplyBattleMoneyRate(u32 money)
{
	return ApplyRewardRate(VAR_MONEY_RATE, money);
}

static u8 GetLiveValue(u8 modifierId)
{
	const struct GameModifier* modifier = &sGameModifiers[modifierId];

	if (modifier->getValue != NULL)
		return modifier->getValue();

	return FlagGet(modifier->flags[0]) ? 1 : 0;
}

static void SetLiveValue(u8 modifierId, u8 value)
{
	const struct GameModifier* modifier = &sGameModifiers[modifierId];

	if (modifier->setValue != NULL)
	{
		modifier->setValue(value);
		return;
	}

	for (u32 i = 0; i < NELEMS(modifier->flags) && modifier->flags[i] != 0; ++i)
		SetFlagFromValue(modifier->flags[i], value);
}

static bool8 IsModifierUnlocked(u8 modifierId)
{
	return FlagGet(sGameModifiers[modifierId].unlockFlag);
}

static bool8 HasStagedChanges(void)
{
	for (u32 i = 0; i < GAME_MODIFIER_COUNT; ++i)
	{
		if (sGameModifiersMenu->staged[i] != GetLiveValue(i))
			return TRUE;
	}

	return FALSE;
}

static void ApplyStagedChanges(void)
{
	//Only touch modifiers that changed, so saving never re-runs a side effect (randomizer facility clear, friendship pass)
	for (u32 i = 0; i < GAME_MODIFIER_COUNT; ++i)
	{
		if (sGameModifiersMenu->staged[i] != GetLiveValue(i))
			SetLiveValue(i, sGameModifiersMenu->staged[i]);
	}
}

//Also caches each locked modifier's progress for the pane, so the box scans run once per visit
static void UnlockCompletedGameModifiers(void)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;

	for (u32 i = 0; i < GAME_MODIFIER_COUNT; ++i)
	{
		const struct GameModifier* modifier = &sGameModifiers[i];
		bool8 conditionMet = FALSE;

		//Already-unlocked entries are skipped, so the expensive checks (dex, boxes) only run while locked
		if (FlagGet(modifier->unlockFlag))
			continue;

		if (modifier->getProgress != NULL)
		{
			menu->progress[i] = modifier->getProgress(&menu->progressGoal[i]);
			conditionMet = menu->progress[i] >= menu->progressGoal[i];
		}

		if (modifier->getMissingTypes != NULL)
			menu->missingTypes[i] = modifier->getMissingTypes();

		if (modifier->isUnlockConditionMet != NULL)
			conditionMet = modifier->isUnlockConditionMet();

		if (modifier->requiresChampion && !FlagGet(FLAG_SYS_GAME_CLEAR))
			conditionMet = FALSE;

		if (conditionMet)
			FlagSet(modifier->unlockFlag);
	}
}

static void MigrateCamomonUnlockFlag(void)
{
	//The old PC script checked and set the Inverse Battles unlock flag for Camomon Battles.
	//A player who actually turned Camomon on through it keeps access.
	if (FlagGet(FLAG_GAMEMODIFIER_INVERSEBATTLES_UNLOCKED)
	&& FlagGet(FLAG_DO_NOT_DISABLE_CAMOMON_BATTLES))
		FlagSet(FLAG_GAMEMODIFIER_CAMOMONBATTLES_UNLOCKED);
}

//GUI
static u8 CountLines(const u8* str)
{
	u8 lines = 1;

	for (; *str != EOS; ++str)
	{
		if (*str == CHAR_NEWLINE)
			++lines;
	}

	return lines;
}

static void PrintTitle(void)
{
	const u8* hint;

	if (sGameModifiersMenu->state == MENU_STATE_SAVE_PROMPT)
		hint = gText_GameModifiersMenu_HintSavePrompt;
	else if (IsModifierUnlocked(sGameModifiersMenu->cursor))
		hint = gText_GameModifiersMenu_HintUnlocked;
	else
		hint = gText_GameModifiersMenu_HintLocked;

	FillWindowPixelBuffer(WIN_TITLE, PIXEL_FILL(COLOUR_BAND));
	AddTextPrinterParameterized4(WIN_TITLE, GAME_MODIFIER_FONT, 6, 1, 0, 0, sTitleColour, -1, gText_GameModifiersMenu_Title);
	AddTextPrinterParameterized4(WIN_TITLE, GAME_MODIFIER_FONT, 234 - GetStringWidth(GAME_MODIFIER_FONT, hint, 0), 1, 0, 0, sTitleColour, -1, hint);
	CopyWindowToVram(WIN_TITLE, COPYWIN_BOTH);
}

//Draws one visible row into the list window's buffer; the caller copies the window to VRAM
static void DrawListRow(u8 row)
{
	u8 modifierId = sGameModifiersMenu->scrollOffset + row;
	u8 y = row * LIST_ROW_HEIGHT;
	bool8 selected = (modifierId == sGameModifiersMenu->cursor);
	u8 bg = selected ? COLOUR_HIGHLIGHT : COLOUR_LIST_BG;
	u8 nameColour[] = {bg, COLOUR_DARK_GREY, COLOUR_LIGHT_GREY};
	u8 valueColour[] = {bg, COLOUR_DARK_GREY, COLOUR_LIGHT_GREY};
	const u8* valueText;

	FillWindowPixelRect(WIN_LIST, PIXEL_FILL(bg), 0, y, 240, LIST_ROW_HEIGHT);

	if (modifierId >= GAME_MODIFIER_COUNT)
		return;

	AddTextPrinterParameterized4(WIN_LIST, GAME_MODIFIER_FONT, 6, y + 1, 0, 0, nameColour, -1, sGameModifiers[modifierId].name);

	if (!IsModifierUnlocked(modifierId))
	{
		valueText = gText_GameModifiersMenu_Locked;
		valueColour[1] = COLOUR_LOCKED;
	}
	else
	{
		u8 staged = sGameModifiersMenu->staged[modifierId];
		valueText = sGameModifiers[modifierId].valueNames[staged];

		if (staged != GetLiveValue(modifierId))
		{
			//Unsaved change
			valueColour[1] = COLOUR_BLUE;
			valueColour[2] = COLOUR_LIGHT_BLUE;
		}
		else if (staged != 0)
		{
			valueColour[1] = COLOUR_GREEN;
			valueColour[2] = COLOUR_LIGHT_GREEN;
		}

		if (selected)
		{
			AddTextPrinterParameterized4(WIN_LIST, GAME_MODIFIER_FONT, VALUE_LEFT_ARROW_X, y + 1, 0, 0, nameColour, -1, gText_GameModifiersMenu_LeftArrow);
			AddTextPrinterParameterized4(WIN_LIST, GAME_MODIFIER_FONT, VALUE_RIGHT_ARROW_X, y + 1, 0, 0, nameColour, -1, gText_GameModifiersMenu_RightArrow);
		}
	}

	AddTextPrinterParameterized4(WIN_LIST, GAME_MODIFIER_FONT, VALUE_COLUMN_CENTER - GetStringWidth(GAME_MODIFIER_FONT, valueText, 0) / 2,
								 y + 1, 0, 0, valueColour, -1, valueText);
}

static void PrintList(void)
{
	for (u32 row = 0; row < LIST_VISIBLE_ROWS; ++row)
		DrawListRow(row);

	CopyWindowToVram(WIN_LIST, COPYWIN_BOTH);
}

//Each list row is exactly two tile rows, so scrolling by one row moves whole tiles in the window buffer
static void ShiftListRows(s8 delta)
{
	u32* pixels = (u32*) GetWindowAttribute(WIN_LIST, WINDOW_TILE_DATA);
	u32 rowWords = (LIST_ROW_HEIGHT / 8) * 30 * TILE_SIZE_4BPP / sizeof(u32);
	u32 keptWords = rowWords * (LIST_VISIBLE_ROWS - 1);

	if (delta > 0) //Content moves up
	{
		for (u32 i = 0; i < keptWords; ++i)
			pixels[i] = pixels[i + rowWords];
	}
	else
	{
		for (u32 i = keptWords; i-- > 0;)
			pixels[i + rowWords] = pixels[i];
	}
}

static void PrintCursorRow(void)
{
	DrawListRow(sGameModifiersMenu->cursor - sGameModifiersMenu->scrollOffset);
	CopyWindowToVram(WIN_LIST, COPYWIN_BOTH);
}

static void PrintPaneLine(u8 line, const u8* str)
{
	AddTextPrinterParameterized4(WIN_DESCRIPTION, GAME_MODIFIER_FONT, 6, PANE_TEXT_TOP + PANE_LINE_HEIGHT * line, 0, 0, sPaneColour, -1, str);
}

static void ClearPane(void)
{
	FillWindowPixelBuffer(WIN_DESCRIPTION, PIXEL_FILL(COLOUR_PANE_BG));
	FillWindowPixelRect(WIN_DESCRIPTION, PIXEL_FILL(COLOUR_BAND), 0, 0, 240, PANE_BAR_HEIGHT); //Separates the pane from the list
}

//Right-aligned on the last line, beside the end of the unlock criteria
static void PrintUnlockProgress(void)
{
	static const u8 sProgressColour[] = {COLOUR_PANE_BG, COLOUR_BLUE, COLOUR_LIGHT_BLUE};
	u8 modifierId = sGameModifiersMenu->cursor;
	u8* end;

	end = ConvertIntToDecimalStringN(gStringVar2, sGameModifiersMenu->progress[modifierId], STR_CONV_MODE_LEFT_ALIGN, 7);
	end = StringCopy(end, gText_GameModifiersMenu_ProgressSeparator);
	ConvertIntToDecimalStringN(end, sGameModifiersMenu->progressGoal[modifierId], STR_CONV_MODE_LEFT_ALIGN, 7);

	AddTextPrinterParameterized4(WIN_DESCRIPTION, GAME_MODIFIER_FONT, 234 - GetStringWidth(GAME_MODIFIER_FONT, gStringVar2, 0),
								 PANE_TEXT_TOP + PANE_LINE_HEIGHT * (PANE_LINE_COUNT - 1), 0, 0, sProgressColour, -1, gStringVar2);
}

//The battle type icons (8x16, src/battle_indicators.c), split across two sheets with a palette each
extern const u8 CamomonsTypeIconsTiles[];
extern const u8 CamomonsTypeIcons2Tiles[];
extern const u16 CamomonsTypeIconsPal[];
extern const u16 CamomonsTypeIcons2Pal[];

#define TYPE_ICON_PITCH 9
#define TYPE_ICON_PAL_TAG 0x2720
#define TYPE_ICON_PAL_TAG_2 0x2721
#define type_icon_image(sheet, type) [type] = {.data = (sheet) + (type) * 64, .size = 64}

static const struct SpriteFrameImage sTypeIconImages[NUMBER_OF_MON_TYPES] =
{
	type_icon_image(CamomonsTypeIcons2Tiles, TYPE_NORMAL),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_FIGHTING),
	type_icon_image(CamomonsTypeIcons2Tiles, TYPE_FLYING),
	type_icon_image(CamomonsTypeIcons2Tiles, TYPE_POISON),
	type_icon_image(CamomonsTypeIcons2Tiles, TYPE_GROUND),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_ROCK),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_BUG),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_GHOST),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_STEEL),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_FIRE),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_WATER),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_GRASS),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_ELECTRIC),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_PSYCHIC),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_ICE),
	type_icon_image(CamomonsTypeIcons2Tiles, TYPE_DRAGON),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_DARK),
	type_icon_image(CamomonsTypeIconsTiles, TYPE_FAIRY),
};

static const struct SpritePalette sTypeIconPalettes[] =
{
	{CamomonsTypeIconsPal, TYPE_ICON_PAL_TAG},
	{CamomonsTypeIcons2Pal, TYPE_ICON_PAL_TAG_2},
};

static const struct OamData sTypeIconOam =
{
	.shape = SPRITE_SHAPE(8x16),
	.size = SPRITE_SIZE(8x16),
	.priority = 0, //Above the pane
};

static const struct SpriteTemplate sTypeIconTemplates[] =
{
	{
		.tileTag = 0xFFFF,
		.paletteTag = TYPE_ICON_PAL_TAG,
		.oam = &sTypeIconOam,
		.anims = gDummySpriteAnimTable,
		.images = sTypeIconImages,
		.affineAnims = gDummySpriteAffineAnimTable,
		.callback = SpriteCallbackDummy,
	},
	{
		.tileTag = 0xFFFF,
		.paletteTag = TYPE_ICON_PAL_TAG_2,
		.oam = &sTypeIconOam,
		.anims = gDummySpriteAnimTable,
		.images = sTypeIconImages,
		.affineAnims = gDummySpriteAffineAnimTable,
		.callback = SpriteCallbackDummy,
	},
};

static bool8 IsTypeOnSecondIconSheet(u8 type)
{
	return sTypeIconImages[type].data == CamomonsTypeIcons2Tiles + type * 64;
}

static void DestroyTypeIcons(void)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;

	for (u32 i = 0; i < menu->typeIconCount; ++i)
		DestroySprite(&gSprites[menu->typeIconSpriteIds[i]]);

	menu->typeIconCount = 0;
}

//One icon per set bit, starting just after the text on the footer's last line
static void CreateTypeIcons(u32 missingTypes, const u8* footer)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;
	const u8* lastLine = footer;
	s16 x, y;

	for (const u8* c = footer; *c != EOS; ++c)
	{
		if (*c == CHAR_NEWLINE)
			lastLine = c + 1;
	}

	x = 6 + GetStringWidth(GAME_MODIFIER_FONT, lastLine, 0) + 4 + 4; //Sprite x is its centre
	y = 8 * sGameModifiersMenuWinTemplates[WIN_DESCRIPTION].tilemapTop + PANE_TEXT_TOP + PANE_LINE_HEIGHT * (PANE_LINE_COUNT - 1) + 9; //Bottom row of the icon is the screen's last line

	for (u32 i = 0; i < NELEMS(sTypeIconPalettes); ++i)
		LoadSpritePalette(&sTypeIconPalettes[i]); //No-op once loaded

	for (u32 i = 0; i < POKEMON_TYPE_COUNT; ++i)
	{
		u8 type = sPokemonTypes[i];
		u8 spriteId;

		if (!(missingTypes & (1 << i)))
			continue;

		spriteId = CreateSprite(&sTypeIconTemplates[IsTypeOnSecondIconSheet(type)], x, y, 0);
		if (spriteId == MAX_SPRITES)
			break;

		RequestSpriteFrameImageCopy(type, gSprites[spriteId].oam.tileNum, gSprites[spriteId].images);
		menu->typeIconSpriteIds[menu->typeIconCount++] = spriteId;
		x += TYPE_ICON_PITCH;
	}
}

//Draws into the pane's buffer only; DrawDescriptionFooter copies it to VRAM
static void DrawDescription(void)
{
	ClearPane();

	if (sGameModifiersMenu->passwordResult == PASSWORD_RESULT_CORRECT)
		PrintPaneLine(0, gText_GameModifiersMenu_PasswordCorrect);
	else if (sGameModifiersMenu->passwordResult == PASSWORD_RESULT_INCORRECT)
		PrintPaneLine(0, gText_GameModifiersMenu_PasswordIncorrect);
	else
		PrintPaneLine(0, sGameModifiers[sGameModifiersMenu->cursor].description);
}

static void DrawDescriptionFooter(void)
{
	const struct GameModifier* modifier = &sGameModifiers[sGameModifiersMenu->cursor];
	const u8* footer;

	DestroyTypeIcons(); //Here rather than in DrawDescription so they leave as the new pane reaches VRAM

	if (sGameModifiersMenu->passwordResult == PASSWORD_RESULT_NONE)
	{
		if (IsModifierUnlocked(sGameModifiersMenu->cursor))
		{
			StringCopy(StringCopy(gStringVar4, gText_GameModifiersMenu_PasswordLabel), modifier->password);
			footer = gStringVar4;
		}
		else
		{
			footer = modifier->unlockCriteria;

			if (modifier->getMissingTypes != NULL)
				CreateTypeIcons(sGameModifiersMenu->missingTypes[sGameModifiersMenu->cursor], footer);
			else if (modifier->getProgress != NULL)
				PrintUnlockProgress();
		}

		//The footer always ends on the pane's last line
		PrintPaneLine(PANE_LINE_COUNT - CountLines(footer), footer);
	}

	CopyWindowToVram(WIN_DESCRIPTION, COPYWIN_BOTH);
}

static void PrintDescription(void)
{
	DrawDescription();
	DrawDescriptionFooter();
}

static void ProcessDeferredRedraw(void)
{
	switch (sGameModifiersMenu->redrawStage)
	{
		case REDRAW_TITLE:
			PrintTitle();
			break;
		case REDRAW_DESCRIPTION:
			DrawDescription();
			break;
		case REDRAW_FOOTER:
			DrawDescriptionFooter();
			sGameModifiersMenu->redrawStage = REDRAW_NONE;
			return;
		default:
			return;
	}

	sGameModifiersMenu->redrawStage++;
}

static void PrintSavePrompt(void)
{
	static const u8* const sOptions[SAVE_PROMPT_OPTION_COUNT] =
	{
		[SAVE_PROMPT_SAVE] = gText_GameModifiersMenu_SaveAndExit,
		[SAVE_PROMPT_DISCARD] = gText_GameModifiersMenu_ExitWithoutSaving,
	};

	ClearPane();
	DestroyTypeIcons();
	PrintPaneLine(0, gText_GameModifiersMenu_SavePrompt);

	for (u32 i = 0; i < SAVE_PROMPT_OPTION_COUNT; ++i)
	{
		u8 y = PANE_TEXT_TOP + PANE_LINE_HEIGHT * (i + 1) + 4;

		if (i == sGameModifiersMenu->saveCursor)
			AddTextPrinterParameterized4(WIN_DESCRIPTION, GAME_MODIFIER_FONT, 10, y, 0, 0, sPaneColour, -1, gText_GameModifiersMenu_SelectorArrow);

		AddTextPrinterParameterized4(WIN_DESCRIPTION, GAME_MODIFIER_FONT, 20, y, 0, 0, sPaneColour, -1, sOptions[i]);
	}

	CopyWindowToVram(WIN_DESCRIPTION, COPYWIN_BOTH);
}

static void RedrawMenu(void)
{
	PrintTitle();
	PrintList();

	if (sGameModifiersMenu->state == MENU_STATE_SAVE_PROMPT)
		PrintSavePrompt();
	else
		PrintDescription();
}

static void CreateScrollArrows(void)
{
	sGameModifiersMenu->scrollArrowPos = sGameModifiersMenu->scrollOffset;
	sGameModifiersMenu->scrollArrowTaskId = AddScrollIndicatorArrowPairParameterized(
		SCROLL_ARROW_UP,
		233, //X
		22, //Top Y
		90, //Bottom Y
		GAME_MODIFIER_COUNT - LIST_VISIBLE_ROWS,
		110,
		110,
		&sGameModifiersMenu->scrollArrowPos
	);
}

static void DestroyScrollArrows(void)
{
	if (sGameModifiersMenu->scrollArrowTaskId != 0xFF)
	{
		RemoveScrollIndicatorArrowPair(sGameModifiersMenu->scrollArrowTaskId);
		sGameModifiersMenu->scrollArrowTaskId = 0xFF;
	}
}

static void MoveCursor(s8 delta)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;

	menu->cursor = (menu->cursor + GAME_MODIFIER_COUNT + delta) % GAME_MODIFIER_COUNT;

	if (menu->cursor < menu->scrollOffset)
		menu->scrollOffset = menu->cursor;
	else if (menu->cursor >= menu->scrollOffset + LIST_VISIBLE_ROWS)
		menu->scrollOffset = menu->cursor - LIST_VISIBLE_ROWS + 1;

	menu->scrollArrowPos = menu->scrollOffset;
}

static void Task_GameModifiersMenu_FadeIn(u8 taskId)
{
	if (!gPaletteFade->active)
		gTasks[taskId].func = Task_GameModifiersMenu_HandleInput;
}

static void HandleListInput(u8 taskId)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;
	u8 modifierId = menu->cursor;
	u16 newKeys = gMain.newKeys;
	u16 repeatedKeys = gMain.newAndRepeatedKeys;

	if (repeatedKeys & (DPAD_UP | DPAD_DOWN))
	{
		u8 oldCursor = menu->cursor;
		u8 oldScroll = menu->scrollOffset;
		s8 scrollDelta;

		menu->passwordResult = PASSWORD_RESULT_NONE;
		MoveCursor((repeatedKeys & DPAD_UP) ? -1 : 1);
		PlaySE(SE_SELECT);

		//Only the rows that change are drawn this frame; the title and pane follow over the next frames
		scrollDelta = menu->scrollOffset - oldScroll;

		if (scrollDelta == 1 || scrollDelta == -1)
			ShiftListRows(scrollDelta);
		else if (scrollDelta != 0)
		{
			PrintList(); //Wrapped around the list
			menu->redrawStage = REDRAW_TITLE;
			return;
		}

		if ((u8) (oldCursor - menu->scrollOffset) < LIST_VISIBLE_ROWS)
			DrawListRow(oldCursor - menu->scrollOffset);

		PrintCursorRow();
		menu->redrawStage = REDRAW_TITLE;
	}
	else if (repeatedKeys & (DPAD_LEFT | DPAD_RIGHT) || newKeys & A_BUTTON)
	{
		u8 count = sGameModifiers[modifierId].valueCount;
		bool8 hadPasswordResult = (menu->passwordResult != PASSWORD_RESULT_NONE);
		menu->passwordResult = PASSWORD_RESULT_NONE;

		if (!IsModifierUnlocked(modifierId))
		{
			if (newKeys & A_BUTTON)
			{
				PlaySE(SE_SELECT);
				BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
				gTasks[taskId].func = Task_GameModifiersMenu_FadeOutToPassword;
			}
			else
			{
				PlaySE(SE_ERROR);
				if (hadPasswordResult)
					menu->redrawStage = REDRAW_DESCRIPTION;
			}
			return;
		}

		if (repeatedKeys & DPAD_LEFT)
			menu->staged[modifierId] = (menu->staged[modifierId] + count - 1) % count;
		else
			menu->staged[modifierId] = (menu->staged[modifierId] + 1) % count;

		PlaySE(SE_SELECT);
		PrintCursorRow();
		if (hadPasswordResult)
			menu->redrawStage = REDRAW_DESCRIPTION;
	}
	else if (newKeys & B_BUTTON)
	{
		menu->passwordResult = PASSWORD_RESULT_NONE;

		if (HasStagedChanges())
		{
			PlaySE(SE_SELECT);
			menu->state = MENU_STATE_SAVE_PROMPT;
			menu->saveCursor = SAVE_PROMPT_SAVE;
			menu->redrawStage = REDRAW_NONE;
			PrintTitle();
			PrintSavePrompt();
		}
		else
		{
			PlaySE(SE_PC_OFF);
			BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
			gTasks[taskId].func = Task_GameModifiersMenu_FadeOutToField;
		}
	}
}

static void HandleSavePromptInput(u8 taskId)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;

	if (gMain.newAndRepeatedKeys & (DPAD_UP | DPAD_DOWN))
	{
		menu->saveCursor ^= 1;
		PlaySE(SE_SELECT);
		PrintSavePrompt();
	}
	else if (gMain.newKeys & A_BUTTON)
	{
		if (menu->saveCursor == SAVE_PROMPT_SAVE)
		{
			ApplyStagedChanges();
			PlaySE(SE_SAVE);
		}
		else
		{
			PlaySE(SE_PC_OFF);
		}

		BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
		gTasks[taskId].func = Task_GameModifiersMenu_FadeOutToField;
	}
	else if (gMain.newKeys & B_BUTTON)
	{
		PlaySE(SE_SELECT);
		menu->state = MENU_STATE_LIST;
		menu->redrawStage = REDRAW_TITLE;
	}
}

static void Task_GameModifiersMenu_HandleInput(u8 taskId)
{
	if (sGameModifiersMenu->state == MENU_STATE_SAVE_PROMPT)
		HandleSavePromptInput(taskId);
	else
		HandleListInput(taskId);

	ProcessDeferredRedraw();
}

static void FreeMenuGraphics(void)
{
	DestroyScrollArrows();
	DestroyTypeIcons();
	FreeAllWindowBuffers();
	Free(sGameModifiersMenu->tilemapPtr);
	sGameModifiersMenu->tilemapPtr = NULL;
}

static void Task_GameModifiersMenu_FadeOutToField(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		FreeMenuGraphics();
		Free(sGameModifiersMenu);
		sGameModifiersMenu = NULL; //Shared with gNewBS, which battle code reads as "no battle struct" when NULL
		SetMainCallback2(CB2_ReturnToFieldContinueScript);
		DestroyTask(taskId);
	}
}

static void Task_GameModifiersMenu_FadeOutToPassword(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		//The menu struct stays allocated so the cursor and staged values survive the naming screen
		FreeMenuGraphics();
		sGameModifiersMenu->returningFromPassword = TRUE;
		gStringVar1[0] = EOS;
		DoNamingScreen(NAMING_SCREEN_ENTER_PASSWORD, gStringVar1, 0, 0, 0, CB2_GameModifiersMenu_ReturnFromPassword);
		DestroyTask(taskId);
	}
}

static void CB2_GameModifiersMenu_ReturnFromPassword(void)
{
	gMain.state = 0;
	SetMainCallback2(CB2_GameModifiersMenu);
}

static void CheckEnteredPassword(void)
{
	struct GameModifiersMenu* menu = sGameModifiersMenu;
	const struct GameModifier* modifier = &sGameModifiers[menu->cursor];

	menu->returningFromPassword = FALSE;

	if (gStringVar1[0] == EOS)
	{
		menu->passwordResult = PASSWORD_RESULT_NONE; //Backed out without typing anything
	}
	else if (StringCompare(gStringVar1, modifier->password) == 0)
	{
		FlagSet(modifier->unlockFlag); //Unlocking is immediate; only value changes wait for the save prompt
		menu->staged[menu->cursor] = GetLiveValue(menu->cursor);
		menu->passwordResult = PASSWORD_RESULT_CORRECT;
		PlaySE(SE_CORRECT);
	}
	else
	{
		menu->passwordResult = PASSWORD_RESULT_INCORRECT;
		PlaySE(SE_ERROR);
	}
}

static void MainCB2_GameModifiersMenu(void)
{
	RunTasks();
	AnimateSprites();
	BuildOamBuffer();
	UpdatePaletteFade();
}

static void VBlankCB_GameModifiersMenu(void)
{
	LoadOam();
	ProcessSpriteCopyRequests();
	TransferPlttBuffer();
}

static void ClearTasksAndGraphicalStructs(void)
{
	ScanlineEffect_Stop();
	ResetTasks();
	ResetSpriteData();
	ResetTempTileDataBuffers();
	ResetPaletteFade();
	FreeAllSpritePalettes();
}

static void ClearVramOamPlttRegs(void)
{
	DmaFill16(3, 0, VRAM, VRAM_SIZE);
	DmaFill32(3, 0, OAM, OAM_SIZE);
	DmaFill16(3, 0, PLTT, PLTT_SIZE);
	SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
	SetGpuReg(REG_OFFSET_BG3CNT, 0);
	SetGpuReg(REG_OFFSET_BG2CNT, 0);
	SetGpuReg(REG_OFFSET_BG1CNT, 0);
	SetGpuReg(REG_OFFSET_BG0CNT, 0);
	SetGpuReg(REG_OFFSET_BG3HOFS, 0);
	SetGpuReg(REG_OFFSET_BG3VOFS, 0);
	SetGpuReg(REG_OFFSET_BG2HOFS, 0);
	SetGpuReg(REG_OFFSET_BG2VOFS, 0);
	SetGpuReg(REG_OFFSET_BG1HOFS, 0);
	SetGpuReg(REG_OFFSET_BG1VOFS, 0);
	SetGpuReg(REG_OFFSET_BG0HOFS, 0);
	SetGpuReg(REG_OFFSET_BG0VOFS, 0);
}

static void CB2_GameModifiersMenu(void)
{
	switch (gMain.state) {
		case 0:
		default:
			SetVBlankCallback(NULL);
			ClearVramOamPlttRegs();
			gMain.state++;
			break;
		case 1:
			ClearTasksAndGraphicalStructs();
			gMain.state++;
			break;
		case 2:
			sGameModifiersMenu->tilemapPtr = Calloc(BG_SCREEN_SIZE);
			ResetBgsAndClearDma3BusyFlags(0);
			InitBgsFromTemplates(0, sGameModifiersMenuBgTemplates, NELEMS(sGameModifiersMenuBgTemplates));
			SetBgTilemapBuffer(0, sGameModifiersMenu->tilemapPtr);
			gMain.state++;
			break;
		case 3:
			LoadPalette(&sGameModifiersMenuBackdrop, 0, sizeof(sGameModifiersMenuBackdrop));
			LoadPalette(sGameModifiersMenuPal, 0xF0, sizeof(sGameModifiersMenuPal));
			gMain.state++;
			break;
		case 4:
			InitWindows(sGameModifiersMenuWinTemplates);
			DeactivateAllTextPrinters();
			for (u32 i = 0; i < WINDOW_COUNT; ++i)
				PutWindowTilemap(i);
			gMain.state++;
			break;
		case 5:
			if (sGameModifiersMenu->returningFromPassword)
				CheckEnteredPassword();
			sGameModifiersMenu->state = MENU_STATE_LIST;
			RedrawMenu();
			CopyBgTilemapBufferToVram(0);
			ShowBg(0);
			gMain.state++;
			break;
		case 6:
			BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
			gMain.state++;
			break;
		case 7:
			SetVBlankCallback(VBlankCB_GameModifiersMenu);
			CreateScrollArrows();
			CreateTask(Task_GameModifiersMenu_FadeIn, 0);
			SetMainCallback2(MainCB2_GameModifiersMenu);
			gMain.state = 0;
			break;
	}
}

static void Task_OpenGameModifiersMenu(u8 taskId)
{
	if (!gPaletteFade->active)
	{
		sGameModifiersMenu = Calloc(sizeof(struct GameModifiersMenu));
		sGameModifiersMenu->scrollArrowTaskId = 0xFF;

		//Runs behind the black screen, since the box scans can take a few frames
		UnlockCompletedGameModifiers();
		MigrateCamomonUnlockFlag();

		for (u32 i = 0; i < GAME_MODIFIER_COUNT; ++i)
			sGameModifiersMenu->staged[i] = GetLiveValue(i);

		PlayRainStoppingSoundEffect();
		gMain.state = 0;
		SetMainCallback2(CB2_GameModifiersMenu);
		DestroyTask(taskId);
	}
}

//@Details: Opens the Game Modifiers terminal. Use with callasm, followed by waitstate.
//			Unlocks any modifier whose condition the player has met first, so progress shows on every PC.
void OpenGameModifiersMenu(void)
{
	FadeScreen(FADE_TO_BLACK, 0);
	CreateTask(Task_OpenGameModifiersMenu, 0);
}

/*
PC main menu (special 0x106)
	Replaces vanilla ScriptMenu_CreatePCMultichoice to add a Game Modifiers row. The multichoice task returns the
	row index, which shifts with the flags below, so NormalizePCMenuResult turns it into a stable PC_MENU_* id.
*/
enum
{
	PC_MENU_STORAGE,
	PC_MENU_PLAYERS_PC,
	PC_MENU_HAWTHORNES_PC,
	PC_MENU_HALL_OF_FAME,
	PC_MENU_LOG_OFF,
	PC_MENU_GAME_MODIFIERS,
	PC_MENU_ROW_COUNT,
};

#define PC_MENU_B_PRESSED 0x7F
#define PC_MENU_WINDOW_WIDTH 14

#define gText_PCMenu_SomeonesPC ((const u8*) 0x8417B9F)
#define gText_PCMenu_LanasPC ((const u8*) 0x8417BAC)
#define gText_PCMenu_PlayersPC ((const u8*) 0x8417BB6)
#define gText_PCMenu_HallOfFame ((const u8*) 0x8417BBE)
#define gText_PCMenu_LogOff ((const u8*) 0x8417BCB)
#define gText_PCMenu_HawthornesPC ((const u8*) 0x8417BD3)

static u8 BuildPCMenuRows(u8* rows)
{
	u8 count = 0;

	rows[count++] = PC_MENU_STORAGE;
	rows[count++] = PC_MENU_PLAYERS_PC;

	if (FlagGet(FLAG_SYS_GAME_CLEAR))
	{
		rows[count++] = PC_MENU_HAWTHORNES_PC;
		rows[count++] = PC_MENU_HALL_OF_FAME;
	}
	else if (FlagGet(FLAG_SYS_POKEDEX_GET))
	{
		rows[count++] = PC_MENU_HAWTHORNES_PC;
	}

	rows[count++] = PC_MENU_GAME_MODIFIERS;
	rows[count++] = PC_MENU_LOG_OFF;
	return count;
}

bool8 CreatePCMenuWithGameModifiers(void)
{
	u8 rows[PC_MENU_ROW_COUNT];
	u8 count, windowId, cursorWidth;

	if (FuncIsActiveTask(Task_MultichoiceMenu_HandleInput) == TRUE)
		return FALSE;

	gSpecialVar_LastResult = 0xFF;
	count = BuildPCMenuRows(rows);
	cursorWidth = GetMenuCursorDimensionByFont(2, 0);
	windowId = CreateWindowFromRect(0, 0, PC_MENU_WINDOW_WIDTH, count * 2);
	SetStandardWindowBorderStyle(windowId, FALSE);

	for (u32 i = 0; i < count; ++i)
	{
		u8 y = 2 + 16 * i;
		const u8* text = NULL;

		switch (rows[i]) {
			case PC_MENU_STORAGE:
				text = FlagGet(FLAG_SYS_NOT_SOMEONES_PC) ? gText_PCMenu_LanasPC : gText_PCMenu_SomeonesPC;
				break;
			case PC_MENU_PLAYERS_PC:
				StringExpandPlaceholders(gStringVar4, gText_PCMenu_PlayersPC);
				Menu_PrintFormatIntlPlayerName(windowId, gStringVar4, cursorWidth, y);
				break;
			case PC_MENU_HAWTHORNES_PC:
				text = gText_PCMenu_HawthornesPC;
				break;
			case PC_MENU_HALL_OF_FAME:
				text = gText_PCMenu_HallOfFame;
				break;
			case PC_MENU_GAME_MODIFIERS:
				text = gText_GameModifiersMenu_Title;
				break;
			case PC_MENU_LOG_OFF:
				text = gText_PCMenu_LogOff;
				break;
		}

		if (text != NULL)
			AddTextPrinterParameterized(windowId, 2, text, cursorWidth, y, 0xFF, NULL);
	}

	Menu_InitCursor(windowId, 2, 0, 2, 16, count, 0);
	InitMultichoiceCheckWrap(FALSE, count, windowId, 0xFF);
	ScheduleBgCopyTilemapToVram(0);
	return TRUE;
}

//@Details: Converts the PC main menu's row index in LASTRESULT into a PC_MENU_* id. Use with callasm after waitstate.
void NormalizePCMenuResult(void)
{
	u8 rows[PC_MENU_ROW_COUNT];
	u8 count = BuildPCMenuRows(rows);

	if (gSpecialVar_LastResult < count)
		gSpecialVar_LastResult = rows[gSpecialVar_LastResult];
	else
		gSpecialVar_LastResult = PC_MENU_B_PRESSED;
}
