#include "defines.h"
#include "defines_battle.h"
#include "../include/option_menu.h"
#include "../include/battle_setup.h"
#include "../include/decompress.h"
#include "../include/event_data.h"
#include "../include/gpu_regs.h"
#include "../include/palette.h"
#include "../include/pokemon.h"
#include "../include/pokemon_storage_system.h"
#include "../include/random.h"
#include "../include/script.h"
#include "../include/string_util.h"
#include "../include/wild_encounter.h"
#include "../include/window.h"
#include "../include/constants/event_objects.h"
#include "../include/constants/items.h"
#include "../include/constants/maps.h"
#include "../include/constants/pokedex.h"
#include "../include/constants/region_map_sections.h"
#include "../include/constants/species.h"
#include "../include/constants/trainer_classes.h"
#include "../include/constants/trainers.h"
#include "../include/constants/tutors.h"
#include "../include/new/ability_tables.h"
#include "../include/new/ai_advanced.h"
#include "../include/new/build_pokemon.h"
#include "../include/new/build_pokemon_2.h"
#include "../include/new/catching.h"
#include "../include/new/dexnav.h"
#include "../include/new/dynamax.h"
#include "../include/new/form_change.h"
#include "../include/new/frontier.h"
#include "../include/new/item.h"
#include "../include/new/learn_move.h"
#include "../include/new/mega.h"
#include "../include/new/multi.h"
#include "../include/new/pokemon_storage_system.h"
#include "../include/new/util2.h"
#include "../include/new/Vanilla_functions.h"
#include "../include/text.h"
#include "../include/overworld.h"
#include "../include/tm_case.h"
#include "../include/text_window.h"
#include "../include/bg.h"
#include "../include/pokemon_summary_screen.h"
#include "../include/menu.h"
#include "../include/new/battle_strings.h"
#include "../include/new/route_experts.h"
#include "../include/pokedex.h"
#include "../include/menu_helpers.h"
#include "../include/gba/m4a_internal.h"
#include "../include/malloc.h"
#include "../include/mgba.h"
#include "../include/sound.h"
#include "../include/constants/songs.h"

void CB2_OptionMenu(void);
bool8 LoadOptionMenuPalette(void);
void LoadOptionMenuItemNames(void);
void Task_OptionMenu(u8 taskId);
void CloseAndSaveOptionMenu(u8 taskId);
u8 OptionMenu_ProcessInput(void);
void BufferOptionMenuString(u8 selection);
void OptionMenu_PickSwitchCancel(void);

// Menu items. A and B both save and close, so no page has a Cancel row.
enum
{
    MENUITEM_TEXTSPEED = 0,
    MENUITEM_BATTLESCENE,
    MENUITEM_BATTLESTYLE,
    MENUITEM_SOUND,
    MENUITEM_BUTTONMODE,
    MENUITEM_FRAMETYPE,
    MENUITEM_COUNT,
};

// Gameplay. Pokemon Selection must stay last: it is hidden until a game modifier unlocks it,
// and the cursor and row layout only handle a hidden row at the bottom of the page.
enum
{
    MENUITEM_GAME_DIFFICULTY,
    MENUITEM_LEVEL_CAPS,
    MENUITEM_AFFECTION_EXP,
    MENUITEM_WILD_ENCOUNTERS,
    MENUITEM_PAGE2_COUNT,
};

// Speed
enum
{
    MENUITEM_OVERWORLD_SPEED,
    MENUITEM_BATTLE_SPEED,
    MENUITEM_SKIP_BATTLE_INTRO,
    MENUITEM_SKIP_CUTSCENES,
    MENUITEM_PAGE3_COUNT,
};

// Convenience
enum
{
    MENUITEM_AUTOSORTBAG,
    MENUITEM_BALL_SHORTCUT,
    MENUITEM_SKIP_NICKNAMING,
    MENUITEM_INSTANT_HMS,
    MENUITEM_NURSE_HEALING,
    MENUITEM_PAGE4_COUNT,
};

// Presentation
enum
{
    MENUITEM_FOLLOWER_POKEMON,
    MENUITEM_SPRITE_TINTS,
    MENUITEM_SIGN_BOX,
    MENUITEM_TEXT_COLOURS,
    MENUITEM_LOW_HEALTH_MUSIC,
    MENUITEM_HOF_MEGAS,
    MENUITEM_PAGE5_COUNT,
};

#define OPTION_MENU_PAGE_COUNT 5

// The bar tilemap has room for six rows between the header and the description box
#define OPTION_MENU_MAX_ROWS 6

// Layout, in pixels unless the name says tiles
#define OPTION_ROW_HEIGHT       16
#define OPTION_FIRST_ROW_Y      16
#define OPTION_LABEL_X          8
#define OPTION_VALUE_X          134
#define OPTION_VALUE_END        230
#define OPTION_CHOICE_GAP       10
#define OPTION_DESC_X           12
#define OPTION_DESC_Y           120
#define OPTION_DESC_WIDTH       216
#define OPTION_DESC_HEIGHT      32
#define OPTION_FONT             2
#define OPTION_BAR_SPLIT_TILE   15 // The arrow between the label and value halves; labels run up to ~111 px
#define OPTION_A_ICON_TILE      24
#define OPTION_B_ICON_TILE      25
#define OPTION_SAVE_TEXT_X      211

// BW bar tiles (sOptionMenuBwTiles)
#define TILE_BLANK              0x00
#define TILE_HEADER_TOP         0x01
#define TILE_HEADER_BOTTOM      0x02
#define TILE_ROW_TOP_LEFT       0x03 // Then light fill, arrow, dark fill, right cap
#define TILE_ROW_BOTTOM_OFFSET  5    // Each bottom-half tile sits 5 after its top half
#define TILE_FOOTER_LEFT        0x0D
#define TILE_FOOTER_MIDDLE      0x0E
#define TILE_FOOTER_RIGHT       0x0F
#define TILE_BACKGROUND         0x10
#define TILE_A_ICON_TOP         0x11
#define TILE_A_ICON_BOTTOM      0x12
#define TILE_B_ICON_BOTTOM      0x13
#define TILE_B_ICON_TOP         0x14

#define PAL_TEXT                5
#define PAL_BAR                 10
#define PAL_BAR_SELECTED        11
#define PAL_FRAME               14

#define FRAME_BASE_TILE         0x1A2

// Text colour indices in PAL_TEXT
#define TEXT_CYAN               1
#define TEXT_WHITE              2
#define TEXT_SHADOW             3
#define TEXT_GREY               5
#define TEXT_LIGHT_SHADOW       14

enum
{
    BG_TEXT,
    BG_BARS,
    BG_FRAME,
};

enum
{
    WIN_TEXT,
};

struct OptionMenu
{
    /*0x00*/ u16 option[MENUITEM_COUNT];
    /*0x??*/ u16 cursorPos;
    /*0x??*/ u8 loadState;
    /*0x??*/ u8 state;
    /*0x??*/ u8 loadPaletteState;
    /*0x??*/ u8 page;
    /*0x??*/ u16 option_secondPage[MENUITEM_PAGE2_COUNT];
    /*0x??*/ u16 option_thirdPage[MENUITEM_PAGE3_COUNT];
    /*0x??*/ u16 option_fourthPage[MENUITEM_PAGE4_COUNT];
    /*0x??*/ u16 option_fifthPage[MENUITEM_PAGE5_COUNT];
    /*0x??*/ u16 barTilemap[BG_SCREEN_SIZE / 2];
    /*0x??*/ u16 frameTilemap[BG_SCREEN_SIZE / 2];
    /*0x??*/ u8 pageDrawStep; // 0 when the current page is fully drawn
};

extern struct OptionMenu *sOptionMenuPtr;

extern const u8 gText_TextSpeed[];
extern const u8 gText_BattleScene[];
extern const u8 gText_BattleStyle[];
extern const u8 gText_Sound[];
extern const u8 gText_ButtonMode[];
extern const u8 gText_Frame[];
extern const u8 gText_OptionsMenu_AutoSortBag[];
extern const u8 gText_OptionsMenu_GameDifficulty[];
extern const u8 gText_OptionsMenu_LevelCaps[];
extern const u8 gText_OptionsMenu_OverworldSpeed[];
extern const u8 gText_OptionsMenu_BattleSpeed[];
extern const u8 gText_OptionsMenu_SkipCutscenes[];
extern const u8 gText_OptionsMenu_SkipNicknaming[];
extern const u8 gText_OptionsMenu_BallShortcut[];
extern const u8 gText_OptionsMenu_NurseHealing[];
extern const u8 gText_OptionsMenu_PokemonSelection[];
extern const u8 gText_OptionsMenu_SignBox[];
extern const u8 gText_OptionsMenu_TextColours[];
extern const u8 gText_OptionsMenu_SpriteTints[];
extern const u8 gText_OptionsMenu_SkipBattleIntro[];
extern const u8 gText_OptionsMenu_LowHealthMusic[];
extern const u8 gText_OptionsMenu_HofMegas[];
extern const u8 gText_OptionsMenu_FollowerPokemon[];
extern const u8 gText_OptionsMenu_InstantHMs[];
extern const u8 gText_OptionsMenu_AffectionExp[];

static const u8 *const sOptionMenuItemsNames[MENUITEM_COUNT] =
{
    [MENUITEM_TEXTSPEED]   = gText_TextSpeed,
    [MENUITEM_BATTLESCENE] = gText_BattleScene,
    [MENUITEM_BATTLESTYLE] = gText_BattleStyle,
    [MENUITEM_SOUND]       = gText_Sound,
    [MENUITEM_BUTTONMODE]  = gText_ButtonMode,
    [MENUITEM_FRAMETYPE]   = gText_Frame,
};
static const u8 *const sOptionMenuItemsNames_SecondPage[MENUITEM_PAGE2_COUNT] =
{
    [MENUITEM_GAME_DIFFICULTY] = gText_OptionsMenu_GameDifficulty,
    [MENUITEM_LEVEL_CAPS] = gText_OptionsMenu_LevelCaps,
    [MENUITEM_AFFECTION_EXP] = gText_OptionsMenu_AffectionExp,
    [MENUITEM_WILD_ENCOUNTERS] = gText_OptionsMenu_PokemonSelection,
};
static const u8 *const sOptionMenuItemsNames_ThirdPage[MENUITEM_PAGE3_COUNT] =
{
    [MENUITEM_OVERWORLD_SPEED] = gText_OptionsMenu_OverworldSpeed,
    [MENUITEM_BATTLE_SPEED] = gText_OptionsMenu_BattleSpeed,
    [MENUITEM_SKIP_BATTLE_INTRO] = gText_OptionsMenu_SkipBattleIntro,
    [MENUITEM_SKIP_CUTSCENES] = gText_OptionsMenu_SkipCutscenes,
};
static const u8 *const sOptionMenuItemsNames_FourthPage[MENUITEM_PAGE4_COUNT] =
{
    [MENUITEM_AUTOSORTBAG] = gText_OptionsMenu_AutoSortBag,
    [MENUITEM_BALL_SHORTCUT] = gText_OptionsMenu_BallShortcut,
    [MENUITEM_SKIP_NICKNAMING] = gText_OptionsMenu_SkipNicknaming,
    [MENUITEM_INSTANT_HMS] = gText_OptionsMenu_InstantHMs,
    [MENUITEM_NURSE_HEALING] = gText_OptionsMenu_NurseHealing,
};
static const u8 *const sOptionMenuItemsNames_FifthPage[MENUITEM_PAGE5_COUNT] =
{
    [MENUITEM_FOLLOWER_POKEMON] = gText_OptionsMenu_FollowerPokemon,
    [MENUITEM_SPRITE_TINTS] = gText_OptionsMenu_SpriteTints,
    [MENUITEM_SIGN_BOX] = gText_OptionsMenu_SignBox,
    [MENUITEM_TEXT_COLOURS] = gText_OptionsMenu_TextColours,
    [MENUITEM_LOW_HEALTH_MUSIC] = gText_OptionsMenu_LowHealthMusic,
    [MENUITEM_HOF_MEGAS] = gText_OptionsMenu_HofMegas,
};

extern const u8 gText_OptionMenuBw_Desc_TextSpeed[];
extern const u8 gText_OptionMenuBw_Desc_BattleScene[];
extern const u8 gText_OptionMenuBw_Desc_BattleStyle[];
extern const u8 gText_OptionMenuBw_Desc_Sound[];
extern const u8 gText_OptionMenuBw_Desc_ButtonMode[];
extern const u8 gText_OptionMenuBw_Desc_Frame[];
extern const u8 gText_OptionMenuBw_Desc_AutoSortBag[];
extern const u8 gText_OptionMenuBw_Desc_SkipCutscenes[];
extern const u8 gText_OptionMenuBw_Desc_SkipNicknaming[];
extern const u8 gText_OptionMenuBw_Desc_BallShortcut[];
extern const u8 gText_OptionMenuBw_Desc_NurseHealing[];
extern const u8 gText_OptionMenuBw_Desc_PokemonSelection[];
extern const u8 gText_OptionMenuBw_Desc_OverworldSpeed[];
extern const u8 gText_OptionMenuBw_Desc_BattleSpeed[];
extern const u8 gText_OptionMenuBw_Desc_SignBox[];
extern const u8 gText_OptionMenuBw_Desc_TextColours[];
extern const u8 gText_OptionMenuBw_Desc_SpriteTints[];
extern const u8 gText_OptionMenuBw_Desc_SkipBattleIntro[];
extern const u8 gText_OptionMenuBw_Desc_LowHealthMusic[];
extern const u8 gText_OptionMenuBw_Desc_HofMegas[];
extern const u8 gText_OptionMenuBw_Desc_FollowerPokemon[];
extern const u8 gText_OptionMenuBw_Desc_InstantHMs[];
extern const u8 gText_OptionMenuBw_Desc_AffectionExp[];

static const u8 *const sOptionMenuDescriptions[MENUITEM_COUNT] =
{
    [MENUITEM_TEXTSPEED]   = gText_OptionMenuBw_Desc_TextSpeed,
    [MENUITEM_BATTLESCENE] = gText_OptionMenuBw_Desc_BattleScene,
    [MENUITEM_BATTLESTYLE] = gText_OptionMenuBw_Desc_BattleStyle,
    [MENUITEM_SOUND]       = gText_OptionMenuBw_Desc_Sound,
    [MENUITEM_BUTTONMODE]  = gText_OptionMenuBw_Desc_ButtonMode,
    [MENUITEM_FRAMETYPE]   = gText_OptionMenuBw_Desc_Frame,
};
static const u8 *const sOptionMenuDescriptions_SecondPage[MENUITEM_PAGE2_COUNT] =
{
    [MENUITEM_GAME_DIFFICULTY] = NULL, // Per-value, see GetOptionDescription
    [MENUITEM_LEVEL_CAPS] = NULL, // Per-value, see GetOptionDescription
    [MENUITEM_AFFECTION_EXP] = gText_OptionMenuBw_Desc_AffectionExp,
    [MENUITEM_WILD_ENCOUNTERS] = gText_OptionMenuBw_Desc_PokemonSelection,
};
static const u8 *const sOptionMenuDescriptions_ThirdPage[MENUITEM_PAGE3_COUNT] =
{
    [MENUITEM_OVERWORLD_SPEED] = gText_OptionMenuBw_Desc_OverworldSpeed,
    [MENUITEM_BATTLE_SPEED] = gText_OptionMenuBw_Desc_BattleSpeed,
    [MENUITEM_SKIP_BATTLE_INTRO] = gText_OptionMenuBw_Desc_SkipBattleIntro,
    [MENUITEM_SKIP_CUTSCENES] = gText_OptionMenuBw_Desc_SkipCutscenes,
};
static const u8 *const sOptionMenuDescriptions_FourthPage[MENUITEM_PAGE4_COUNT] =
{
    [MENUITEM_AUTOSORTBAG] = gText_OptionMenuBw_Desc_AutoSortBag,
    [MENUITEM_BALL_SHORTCUT] = gText_OptionMenuBw_Desc_BallShortcut,
    [MENUITEM_SKIP_NICKNAMING] = gText_OptionMenuBw_Desc_SkipNicknaming,
    [MENUITEM_INSTANT_HMS] = gText_OptionMenuBw_Desc_InstantHMs,
    [MENUITEM_NURSE_HEALING] = gText_OptionMenuBw_Desc_NurseHealing,
};
static const u8 *const sOptionMenuDescriptions_FifthPage[MENUITEM_PAGE5_COUNT] =
{
    [MENUITEM_FOLLOWER_POKEMON] = gText_OptionMenuBw_Desc_FollowerPokemon,
    [MENUITEM_SPRITE_TINTS] = gText_OptionMenuBw_Desc_SpriteTints,
    [MENUITEM_SIGN_BOX] = gText_OptionMenuBw_Desc_SignBox,
    [MENUITEM_TEXT_COLOURS] = gText_OptionMenuBw_Desc_TextColours,
    [MENUITEM_LOW_HEALTH_MUSIC] = gText_OptionMenuBw_Desc_LowHealthMusic,
    [MENUITEM_HOF_MEGAS] = gText_OptionMenuBw_Desc_HofMegas,
};

extern const u8 gText_TextSpeedSlow[];
extern const u8 gText_TextSpeedMed[];
extern const u8 gText_TextSpeedFast[];
extern const u8 gText_TextSpeedInstant[];
extern const u8 gText_BattleSceneOn[];
extern const u8 gText_BattleSceneOff[];
extern const u8 gText_BattleStyleShift[];
extern const u8 gText_BattleStyleSet[];
extern const u8 gText_SoundMono[];
extern const u8 gText_SoundStereo[];
extern const u8 gText_OptionsMenu_ButtonMode_Default[];
extern const u8 gText_ButtonTypeLEqualsA[];
extern const u8 gText_FrameType[];
extern const u8 gText_OptionsMenu_On[];
extern const u8 gText_OptionsMenu_Off[];
extern const u8 gText_OptionsMenu_AutoSortBag_ByName[];
extern const u8 gText_OptionsMenu_AutoSortBag_ByType[];
extern const u8 gText_OptionsMenu_AutoSortBag_ByAmount[];
extern const u8 gText_OptionsMenu_GameDifficulty_Standard[];
extern const u8 gText_OptionsMenu_GameDifficulty_Hard[];
extern const u8 gText_OptionsMenu_GameDifficulty_ExtraHard[];
extern const u8 gText_OptionsMenu_LevelCaps_Soft[];
extern const u8 gText_OptionsMenu_LevelCaps_Hard[];
extern const u8 gText_OptionsMenu_LevelCaps_ExtraHard[];
extern const u8 gText_OptionsMenu_BallShortcut_Optimal[];
extern const u8 gText_OptionsMenu_BallShortcut_LastUsed[];
extern const u8 gText_OptionsMenu_NurseHealing_Default[];
extern const u8 gText_OptionsMenu_NurseHealing_Short[];
extern const u8 gText_OptionsMenu_PokemonSelection_Standard[];
extern const u8 gText_OptionsMenu_PokemonSelection_Divergent[];
extern const u8 gText_OptionsMenu_OverworldSpeed_Normal[];
extern const u8 gText_OptionsMenu_OverworldSpeed_2x[];
extern const u8 gText_OptionsMenu_OverworldSpeed_3x[];
extern const u8 gText_OptionsMenu_OverworldSpeed_4x[];
extern const u8 gText_OptionsMenu_BattleSpeed_Normal[];
extern const u8 gText_OptionsMenu_BattleSpeed_2x[];
extern const u8 gText_OptionsMenu_BattleSpeed_3x[];
extern const u8 gText_OptionsMenu_BattleSpeed_4x[];
extern const u8 gText_OptionsMenu_SignBox_Beige[];
extern const u8 gText_OptionsMenu_SignBox_Plain[];
extern const u8 gText_OptionsMenu_TextColours_Default[];
extern const u8 gText_OptionsMenu_TextColours_BlackOnly[];

static const u8 *const sTextSpeedOptions[] =
{
    gText_TextSpeedSlow,
    gText_TextSpeedMed,
    gText_TextSpeedFast,
#ifdef INSTANT_TEXT
    gText_TextSpeedInstant,
#endif
};
static const u8 *const sBattleSceneOptions[] =
{
    gText_BattleSceneOn,
    gText_BattleSceneOff
};
static const u8 *const sBattleStyleOptions[] =
{
    gText_BattleStyleShift,
    gText_BattleStyleSet
};
static const u8 *const sSoundOptions[] =
{
    gText_SoundMono,
    gText_SoundStereo
};
// Only Default and L=A are offered; the menu row index is mapped to the saved mode on load/save
static const u8 *const sButtonTypeOptions[] =
{
    gText_OptionsMenu_ButtonMode_Default,
	gText_ButtonTypeLEqualsA
};

static const u8 *const sAutoSortBagOptions[] =
{
    gText_OptionsMenu_Off,
	gText_OptionsMenu_AutoSortBag_ByName,
    gText_OptionsMenu_AutoSortBag_ByType,
    gText_OptionsMenu_AutoSortBag_ByAmount,
};
static const u8 *const sGameDifficultyOptions[] =
{
	gText_OptionsMenu_GameDifficulty_Standard,
	gText_OptionsMenu_GameDifficulty_Hard,
	gText_OptionsMenu_GameDifficulty_ExtraHard,
};
static const u8 *const sLevelCapsOptions[] =
{
	gText_OptionsMenu_LevelCaps_Soft,
	gText_OptionsMenu_LevelCaps_Hard,
	gText_OptionsMenu_LevelCaps_ExtraHard,
};
static const u8 *const sSkipCutscenesOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sSkipNicknamingOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sBallShortcutOptions[] =
{
    gText_OptionsMenu_BallShortcut_Optimal,
    gText_OptionsMenu_BallShortcut_LastUsed,
};
static const u8 *const sNurseHealingOptions[] =
{
    gText_OptionsMenu_NurseHealing_Default,
    gText_OptionsMenu_NurseHealing_Short,
};
static const u8 *const sOverworldSpeedOptions[] =
{
    [OPTIONS_OVERWORLD_SPEED_NORMAL] = gText_OptionsMenu_OverworldSpeed_Normal,
    [OPTIONS_OVERWORLD_SPEED_2X] = gText_OptionsMenu_OverworldSpeed_2x,
    [OPTIONS_OVERWORLD_SPEED_3X] = gText_OptionsMenu_OverworldSpeed_3x,
    [OPTIONS_OVERWORLD_SPEED_4X] = gText_OptionsMenu_OverworldSpeed_4x,
};
static const u8 *const sBattleSpeedOptions[] =
{
    [OPTIONS_BATTLE_SPEED_NORMAL] = gText_OptionsMenu_BattleSpeed_Normal,
    [OPTIONS_BATTLE_SPEED_2X] = gText_OptionsMenu_BattleSpeed_2x,
    [OPTIONS_BATTLE_SPEED_3X] = gText_OptionsMenu_BattleSpeed_3x,
    [OPTIONS_BATTLE_SPEED_4X] = gText_OptionsMenu_BattleSpeed_4x,
};
static const u8 *const sSignBoxOptions[] =
{
    gText_OptionsMenu_SignBox_Beige,
    gText_OptionsMenu_SignBox_Plain,
};
static const u8 *const sTextColoursOptions[] =
{
    gText_OptionsMenu_TextColours_Default,
    gText_OptionsMenu_TextColours_BlackOnly,
};
static const u8 *const sWildEncountersOptions[] =
{
    gText_OptionsMenu_PokemonSelection_Standard,
    gText_OptionsMenu_PokemonSelection_Divergent,
};
static const u8 *const sSpriteTintsOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sSkipBattleIntroOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sLowHealthMusicOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sHofMegasOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sFollowerPokemonOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sInstantHMsOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};
static const u8 *const sAffectionExpOptions[] =
{
    gText_OptionsMenu_Off,
    gText_OptionsMenu_On,
};

// The frame type row builds its text at runtime, so it has no table here
static const u8 *const *const sOptionMenuItemChoices[MENUITEM_COUNT] =
{
    [MENUITEM_TEXTSPEED]   = sTextSpeedOptions,
    [MENUITEM_BATTLESCENE] = sBattleSceneOptions,
    [MENUITEM_BATTLESTYLE] = sBattleStyleOptions,
    [MENUITEM_SOUND]       = sSoundOptions,
    [MENUITEM_BUTTONMODE]  = sButtonTypeOptions,
    [MENUITEM_FRAMETYPE]   = NULL,
};
static const u8 *const *const sOptionMenuItemChoices_SecondPage[MENUITEM_PAGE2_COUNT] =
{
    [MENUITEM_GAME_DIFFICULTY] = sGameDifficultyOptions,
    [MENUITEM_LEVEL_CAPS] = sLevelCapsOptions,
    [MENUITEM_AFFECTION_EXP] = sAffectionExpOptions,
    [MENUITEM_WILD_ENCOUNTERS] = sWildEncountersOptions,
};
static const u8 *const *const sOptionMenuItemChoices_ThirdPage[MENUITEM_PAGE3_COUNT] =
{
    [MENUITEM_OVERWORLD_SPEED] = sOverworldSpeedOptions,
    [MENUITEM_BATTLE_SPEED] = sBattleSpeedOptions,
    [MENUITEM_SKIP_BATTLE_INTRO] = sSkipBattleIntroOptions,
    [MENUITEM_SKIP_CUTSCENES] = sSkipCutscenesOptions,
};
static const u8 *const *const sOptionMenuItemChoices_FourthPage[MENUITEM_PAGE4_COUNT] =
{
    [MENUITEM_AUTOSORTBAG] = sAutoSortBagOptions,
    [MENUITEM_BALL_SHORTCUT] = sBallShortcutOptions,
    [MENUITEM_SKIP_NICKNAMING] = sSkipNicknamingOptions,
    [MENUITEM_INSTANT_HMS] = sInstantHMsOptions,
    [MENUITEM_NURSE_HEALING] = sNurseHealingOptions,
};
static const u8 *const *const sOptionMenuItemChoices_FifthPage[MENUITEM_PAGE5_COUNT] =
{
    [MENUITEM_FOLLOWER_POKEMON] = sFollowerPokemonOptions,
    [MENUITEM_SPRITE_TINTS] = sSpriteTintsOptions,
    [MENUITEM_SIGN_BOX] = sSignBoxOptions,
    [MENUITEM_TEXT_COLOURS] = sTextColoursOptions,
    [MENUITEM_LOW_HEALTH_MUSIC] = sLowHealthMusicOptions,
    [MENUITEM_HOF_MEGAS] = sHofMegasOptions,
};

// # of choices per option
static const u16 sOptionMenuItemCounts[MENUITEM_COUNT] = {ARRAY_COUNT(sTextSpeedOptions), 2, 2, 2, 2, 10};
static const u16 sOptionMenuItemCounts_SecondPage[MENUITEM_PAGE2_COUNT] =
{
    [MENUITEM_GAME_DIFFICULTY] = ARRAY_COUNT(sGameDifficultyOptions),
    [MENUITEM_LEVEL_CAPS] = ARRAY_COUNT(sLevelCapsOptions),
    [MENUITEM_AFFECTION_EXP] = ARRAY_COUNT(sAffectionExpOptions),
    [MENUITEM_WILD_ENCOUNTERS] = ARRAY_COUNT(sWildEncountersOptions),
};
static const u16 sOptionMenuItemCounts_ThirdPage[MENUITEM_PAGE3_COUNT] =
{
    [MENUITEM_OVERWORLD_SPEED] = OPTIONS_OVERWORLD_SPEED_COUNT,
    [MENUITEM_BATTLE_SPEED] = OPTIONS_BATTLE_SPEED_COUNT,
    [MENUITEM_SKIP_BATTLE_INTRO] = ARRAY_COUNT(sSkipBattleIntroOptions),
    [MENUITEM_SKIP_CUTSCENES] = ARRAY_COUNT(sSkipCutscenesOptions),
};
static const u16 sOptionMenuItemCounts_FourthPage[MENUITEM_PAGE4_COUNT] =
{
    [MENUITEM_AUTOSORTBAG] = ARRAY_COUNT(sAutoSortBagOptions),
    [MENUITEM_BALL_SHORTCUT] = ARRAY_COUNT(sBallShortcutOptions),
    [MENUITEM_SKIP_NICKNAMING] = ARRAY_COUNT(sSkipNicknamingOptions),
    [MENUITEM_INSTANT_HMS] = ARRAY_COUNT(sInstantHMsOptions),
    [MENUITEM_NURSE_HEALING] = ARRAY_COUNT(sNurseHealingOptions),
};
static const u16 sOptionMenuItemCounts_FifthPage[MENUITEM_PAGE5_COUNT] =
{
    [MENUITEM_FOLLOWER_POKEMON] = ARRAY_COUNT(sFollowerPokemonOptions),
    [MENUITEM_SPRITE_TINTS] = ARRAY_COUNT(sSpriteTintsOptions),
    [MENUITEM_SIGN_BOX] = ARRAY_COUNT(sSignBoxOptions),
    [MENUITEM_TEXT_COLOURS] = ARRAY_COUNT(sTextColoursOptions),
    [MENUITEM_LOW_HEALTH_MUSIC] = ARRAY_COUNT(sLowHealthMusicOptions),
    [MENUITEM_HOF_MEGAS] = ARRAY_COUNT(sHofMegasOptions),
};

static const struct BgTemplate sOptionMenuBgTemplates[] =
{
    {
        .bg = BG_TEXT,
        .charBaseIndex = 1,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
    {
        .bg = BG_BARS,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0,
    },
    {
        .bg = BG_FRAME,
        .charBaseIndex = 0, // Shares the bar tiles' block; the frame loads at FRAME_BASE_TILE
        .mapBaseIndex = 29,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0,
    },
};

static const struct WindowTemplate sOptionMenuWinTemplates[] __attribute__((aligned(4))) =
{
    [WIN_TEXT] =
    {
        .bg = BG_TEXT,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = 30,
        .height = 20,
        .paletteNum = PAL_TEXT,
        .baseBlock = 0,
    },
    DUMMY_WIN_TEMPLATE,
};

// BW-style option menu art from Shiny-Miner/FR-OptionMenu (Compumax)
static const u32 sOptionMenuBwTiles[] =
{
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, // 0x00
    0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x22222222, 0x22222222, // 0x01
    0x33333333, 0x44444444, 0x55555555, 0x66666666, 0xBBBBBBBB, 0xBBBBBBBB, 0xAAAAAAAA, 0x33333333, // 0x02
    0xDDDD3333, 0xEEEFD333, 0xDDDEFD33, 0xAAADED33, 0xAAADED33, 0xAAADED33, 0xAAADED33, 0xAAADED33, // 0x03
    0xDDDDDDDD, 0xEEEEEEEE, 0xDDDDDDDD, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, // 0x04
    0xDDDDDDDD, 0xEEEEEEEE, 0xDDDDDDDD, 0xCCCCBAAA, 0xCCCCAAAA, 0xCCCBAAAA, 0xCCCAAAAA, 0xCCBAAAAA, // 0x05
    0xDDDDDDDD, 0xEEEEEEEE, 0xDDDDDDDD, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, // 0x06
    0x333DDDDD, 0x33DFEEEE, 0x3DFEDDDD, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, // 0x07
    0xAAADED33, 0xAAADED33, 0xAAADED33, 0xAAADED33, 0xAAADED33, 0xAAADED33, 0xDDDEFD33, 0xEEEFD333, // 0x08
    0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA, 0xDDDDDDDD, 0xEEEEEEEE, // 0x09
    0xCBAAAAAA, 0xCCBAAAAA, 0xCCCAAAAA, 0xCCCBAAAA, 0xCCCCAAAA, 0xCCCCBAAA, 0xDDDDDDDD, 0xEEEEEEEE, // 0x0A
    0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xDDDDDDDD, 0xEEEEEEEE, // 0x0B
    0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DEDCCCC, 0x3DFEDDDD, 0x33DFEEEE, // 0x0C
    0xDDDD3333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, // 0x0D
    0xDDDDDDDD, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, // 0x0E
    0x333DDDDD, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, // 0x0F
    0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, 0x33333333, // 0x10
    0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x17999991, 0x79997999, 0x79979799, 0x79979799, // 0x11
    0x79977799, 0x79979799, 0x57999997, 0x66777776, 0xBBBBBBBB, 0xBBBBBBBB, 0xAAAAAAAA, 0x33333333, // 0x12
    0x79979799, 0x79987799, 0x57999997, 0x66777776, 0xBBBBBBBB, 0xBBBBBBBB, 0xAAAAAAAA, 0x33333333, // 0x13
    0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x17999991, 0x79987799, 0x79979799, 0x79987799, // 0x14
};

static const u16 sOptionMenuBwTextPal[16] =
{
    RGB(0, 0, 0), RGB(8, 27, 28), RGB(31, 31, 31), RGB(10, 10, 11),
    RGB(12, 12, 12), RGB(13, 14, 13), RGB(0, 0, 0), RGB(0, 0, 0),
    RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0),
    RGB(0, 0, 0), RGB(0, 0, 0), RGB(26, 26, 25), RGB(0, 0, 0),
};

// 7-9 only colour the A/B icons; brightened from the source art's dim grey badge
static const u16 sOptionMenuBwBarPal[16] =
{
    RGB(0, 0, 0), RGB(1, 1, 1), RGB(2, 2, 2), RGB(3, 3, 3),
    RGB(4, 4, 4), RGB(5, 5, 5), RGB(6, 6, 6), RGB(6, 6, 7),
    RGB(18, 18, 19), RGB(29, 29, 29), RGB(9, 10, 10), RGB(7, 8, 8),
    RGB(5, 6, 6), RGB(5, 5, 7), RGB(12, 22, 22), RGB(8, 15, 16),
};

static const u16 sOptionMenuBwBarSelectedPal[16] =
{
    RGB(0, 0, 0), RGB(1, 1, 1), RGB(2, 2, 2), RGB(3, 3, 3),
    RGB(4, 4, 4), RGB(5, 5, 5), RGB(6, 6, 6), RGB(7, 7, 7),
    RGB(8, 8, 8), RGB(9, 9, 9), RGB(11, 14, 17), RGB(8, 11, 14),
    RGB(6, 9, 12), RGB(9, 12, 15), RGB(27, 31, 31), RGB(13, 23, 25),
};

static const u8 sTextColor_Label[]      = {TEXT_COLOR_TRANSPARENT, TEXT_CYAN,  TEXT_SHADOW};
static const u8 sTextColor_Header[]     = {TEXT_COLOR_TRANSPARENT, TEXT_WHITE, TEXT_SHADOW};
static const u8 sTextColor_Chosen[]     = {TEXT_COLOR_TRANSPARENT, TEXT_CYAN,  TEXT_SHADOW};
static const u8 sTextColor_NotChosen[]  = {TEXT_COLOR_TRANSPARENT, TEXT_GREY,  TEXT_SHADOW};
static const u8 sTextColor_Description[] = {TEXT_COLOR_TRANSPARENT, TEXT_GREY, TEXT_LIGHT_SHADOW};

static const u8 sText_ArrowLeft[]  = {0x7B, EOS};
static const u8 sText_ArrowRight[] = {0x7C, EOS};

static u16 *GetPageOptions(u8 page)
{
    switch (page)
    {
        case 1:  return sOptionMenuPtr->option_secondPage;
        case 2:  return sOptionMenuPtr->option_thirdPage;
        case 3:  return sOptionMenuPtr->option_fourthPage;
        case 4:  return sOptionMenuPtr->option_fifthPage;
        default: return sOptionMenuPtr->option;
    }
}

static const u8 *const *GetPageItemNames(u8 page)
{
    switch (page)
    {
        case 1:  return sOptionMenuItemsNames_SecondPage;
        case 2:  return sOptionMenuItemsNames_ThirdPage;
        case 3:  return sOptionMenuItemsNames_FourthPage;
        case 4:  return sOptionMenuItemsNames_FifthPage;
        default: return sOptionMenuItemsNames;
    }
}

static const u8 *const *GetPageDescriptions(u8 page)
{
    switch (page)
    {
        case 1:  return sOptionMenuDescriptions_SecondPage;
        case 2:  return sOptionMenuDescriptions_ThirdPage;
        case 3:  return sOptionMenuDescriptions_FourthPage;
        case 4:  return sOptionMenuDescriptions_FifthPage;
        default: return sOptionMenuDescriptions;
    }
}

static const u8 *const *const *GetPageItemChoices(u8 page)
{
    switch (page)
    {
        case 1:  return sOptionMenuItemChoices_SecondPage;
        case 2:  return sOptionMenuItemChoices_ThirdPage;
        case 3:  return sOptionMenuItemChoices_FourthPage;
        case 4:  return sOptionMenuItemChoices_FifthPage;
        default: return sOptionMenuItemChoices;
    }
}

static const u16 *GetPageItemCounts(u8 page)
{
    switch (page)
    {
        case 1:  return sOptionMenuItemCounts_SecondPage;
        case 2:  return sOptionMenuItemCounts_ThirdPage;
        case 3:  return sOptionMenuItemCounts_FourthPage;
        case 4:  return sOptionMenuItemCounts_FifthPage;
        default: return sOptionMenuItemCounts;
    }
}

static u8 GetPageItemCount(u8 page)
{
    switch (page)
    {
        case 1:  return MENUITEM_PAGE2_COUNT;
        case 2:  return MENUITEM_PAGE3_COUNT;
        case 3:  return MENUITEM_PAGE4_COUNT;
        case 4:  return MENUITEM_PAGE5_COUNT;
        default: return MENUITEM_COUNT;
    }
}

static bool8 IsPageRowHidden(u8 page, u8 menuItem)
{
    return page == 1
        && menuItem == MENUITEM_WILD_ENCOUNTERS
        && !FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS_OPTION_SHOWN);
}

static u8 GetPageVisibleRowCount(u8 page)
{
    u8 count = GetPageItemCount(page);

    if (page == 1 && !FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS_OPTION_SHOWN))
        count--;
    return count;
}

static u8 GetRowTextY(u8 visualRow)
{
    return OPTION_FIRST_ROW_Y + visualRow * OPTION_ROW_HEIGHT + 1;
}

void CB2_OptionsMenuFromStartMenu(void)
{
    u8 i;

    if (gMain.savedCallback == NULL)
        gMain.savedCallback = CB2_ReturnToFieldWithOpenMenu;
    sOptionMenuPtr = AllocZeroed(sizeof(struct OptionMenu));
    sOptionMenuPtr->loadState = 0;
    sOptionMenuPtr->loadPaletteState = 0;
    sOptionMenuPtr->state = 0;
    sOptionMenuPtr->cursorPos = 0;
    sOptionMenuPtr->option[MENUITEM_TEXTSPEED] = gSaveBlock2->optionsTextSpeed;
    sOptionMenuPtr->option[MENUITEM_BATTLESCENE] = gSaveBlock2->optionsBattleSceneOff;
    sOptionMenuPtr->option[MENUITEM_BATTLESTYLE] = gSaveBlock2->optionsBattleStyle;
    sOptionMenuPtr->option[MENUITEM_SOUND] = gSaveBlock2->optionsSound;
    sOptionMenuPtr->option[MENUITEM_BUTTONMODE] = (gSaveBlock2->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A) ? 1 : 0;
    sOptionMenuPtr->option[MENUITEM_FRAMETYPE] = gSaveBlock2->optionsWindowFrameType;
    sOptionMenuPtr->option_fourthPage[MENUITEM_AUTOSORTBAG] = VarGet(VAR_AUTO_SORT_BAG);
    sOptionMenuPtr->option_thirdPage[MENUITEM_SKIP_CUTSCENES] = FlagGet(FLAG_SKIP_CUTSCENES) ? 1 : 0;
    sOptionMenuPtr->option_fourthPage[MENUITEM_SKIP_NICKNAMING] = FlagGet(FLAG_DONT_OFFER_NICKNAMES_BATTLE) ? 1 : 0;
    sOptionMenuPtr->option_fourthPage[MENUITEM_BALL_SHORTCUT] = FlagGet(FLAG_OPTIONS_LAST_USED_BALL) ? 1 : 0;
    sOptionMenuPtr->option_fourthPage[MENUITEM_NURSE_HEALING] = FlagGet(FLAG_OPTIONS_SHORT_NURSE_HEAL) ? 1 : 0;
    sOptionMenuPtr->option_secondPage[MENUITEM_WILD_ENCOUNTERS] = FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS) ? 1 : 0;
    sOptionMenuPtr->option_secondPage[MENUITEM_GAME_DIFFICULTY] = VarGet(VAR_DIFFICULTY_SETTING);
    sOptionMenuPtr->option_secondPage[MENUITEM_LEVEL_CAPS] = VarGet(VAR_LEVEL_CAPS);
    sOptionMenuPtr->option_thirdPage[MENUITEM_OVERWORLD_SPEED] = VarGet(VAR_OVERWORLD_SPEED);
    if (sOptionMenuPtr->option_thirdPage[MENUITEM_OVERWORLD_SPEED] >= OPTIONS_OVERWORLD_SPEED_COUNT)
        sOptionMenuPtr->option_thirdPage[MENUITEM_OVERWORLD_SPEED] = OPTIONS_OVERWORLD_SPEED_NORMAL;
    sOptionMenuPtr->option_thirdPage[MENUITEM_BATTLE_SPEED] = VarGet(VAR_BATTLE_SPEED);
    if (sOptionMenuPtr->option_thirdPage[MENUITEM_BATTLE_SPEED] >= OPTIONS_BATTLE_SPEED_COUNT)
        sOptionMenuPtr->option_thirdPage[MENUITEM_BATTLE_SPEED] = OPTIONS_BATTLE_SPEED_NORMAL;
    sOptionMenuPtr->option_fifthPage[MENUITEM_SIGN_BOX] = FlagGet(FLAG_OPTIONS_PLAIN_SIGN_BOX) ? 1 : 0;
    sOptionMenuPtr->option_fifthPage[MENUITEM_TEXT_COLOURS] = FlagGet(FLAG_OPTIONS_BLACK_TEXT) ? 1 : 0;
    sOptionMenuPtr->option_fifthPage[MENUITEM_SPRITE_TINTS] = FlagGet(FLAG_OPTIONS_SPRITE_TINTS) ? 1 : 0;
    sOptionMenuPtr->option_thirdPage[MENUITEM_SKIP_BATTLE_INTRO] = FlagGet(FLAG_OPTIONS_SKIP_BATTLE_INTRO_SLIDE) ? 1 : 0;
    sOptionMenuPtr->option_fifthPage[MENUITEM_LOW_HEALTH_MUSIC] = FlagGet(FLAG_OPTIONS_LOW_HEALTH_MUSIC_OFF) ? 0 : 1;
    sOptionMenuPtr->option_fifthPage[MENUITEM_HOF_MEGAS] = FlagGet(FLAG_OPTIONS_HOF_MEGAS_OFF) ? 0 : 1;
    sOptionMenuPtr->option_fifthPage[MENUITEM_FOLLOWER_POKEMON] = FlagGet(FLAG_OPTIONS_FOLLOWER_POKEMON_OFF) ? 0 : 1;
    sOptionMenuPtr->option_fourthPage[MENUITEM_INSTANT_HMS] = FlagGet(FLAG_OPTIONS_INSTANT_HMS) ? 1 : 0;
    sOptionMenuPtr->option_secondPage[MENUITEM_AFFECTION_EXP] = FlagGet(FLAG_OPTIONS_AFFECTION_EXP_OFF) ? 0 : 1;

    VarSet(VAR_TEMP_2, VarGet(VAR_LEVEL_CAPS));
    FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS) ? FlagSet(FLAG_TEMP_C) : FlagClear(FLAG_TEMP_C);

    for (i = 0; i < MENUITEM_COUNT; i++)
    {
        if (sOptionMenuPtr->option[i] > (sOptionMenuItemCounts[i]) - 1)
            sOptionMenuPtr->option[i] = 0;
    }
    SetMainCallback2(CB2_OptionMenu);
}

static void InitOptionMenuBwBg(void)
{
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sOptionMenuBgTemplates, NELEMS(sOptionMenuBgTemplates));
    SetBgTilemapBuffer(BG_BARS, sOptionMenuPtr->barTilemap);
    SetBgTilemapBuffer(BG_FRAME, sOptionMenuPtr->frameTilemap);
    ChangeBgX(BG_TEXT, 0, 0);
    ChangeBgY(BG_TEXT, 0, 0);
    ChangeBgX(BG_BARS, 0, 0);
    ChangeBgY(BG_BARS, 0, 0);
    ChangeBgX(BG_FRAME, 0, 0);
    ChangeBgY(BG_FRAME, 0, 0);
    InitWindows(sOptionMenuWinTemplates);
    DeactivateAllTextPrinters();
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(BG_TEXT);
    ShowBg(BG_BARS);
    ShowBg(BG_FRAME);
}

static void LoadOptionMenuFrameGfx(u8 frameType)
{
    LoadBgTiles(BG_FRAME, GetUserFrameGraphicsInfo(frameType)->tiles, 0x120, FRAME_BASE_TILE);
    LoadPalette(GetUserFrameGraphicsInfo(frameType)->palette, PAL_FRAME * 0x10, 0x20);
}

// The selected row is the same tiles in the brighter palette
static void DrawOptionMenuBars(void)
{
    u8 page = sOptionMenuPtr->page;
    u8 rows = GetPageVisibleRowCount(page);
    u8 selected = sOptionMenuPtr->cursorPos;
    u8 i, half, y, pal;
    u16 tile;

    FillBgTilemapBufferRect(BG_BARS, TILE_HEADER_TOP, 0, 0, 30, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_HEADER_BOTTOM, 0, 1, 30, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_A_ICON_TOP, OPTION_A_ICON_TILE, 0, 1, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_A_ICON_BOTTOM, OPTION_A_ICON_TILE, 1, 1, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_B_ICON_TOP, OPTION_B_ICON_TILE, 0, 1, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_B_ICON_BOTTOM, OPTION_B_ICON_TILE, 1, 1, 1, PAL_BAR);

    for (i = 0; i < OPTION_MENU_MAX_ROWS; i++)
    {
        for (half = 0; half < 2; half++)
        {
            y = 2 + i * 2 + half;
            if (i >= rows)
            {
                FillBgTilemapBufferRect(BG_BARS, TILE_BACKGROUND, 0, y, 30, 1, PAL_BAR);
                continue;
            }

            pal = (i == selected) ? PAL_BAR_SELECTED : PAL_BAR;
            tile = TILE_ROW_TOP_LEFT + half * TILE_ROW_BOTTOM_OFFSET;
            FillBgTilemapBufferRect(BG_BARS, tile + 0, 0, y, 1, 1, pal);
            FillBgTilemapBufferRect(BG_BARS, tile + 1, 1, y, OPTION_BAR_SPLIT_TILE - 1, 1, pal);
            FillBgTilemapBufferRect(BG_BARS, tile + 2, OPTION_BAR_SPLIT_TILE, y, 1, 1, pal);
            FillBgTilemapBufferRect(BG_BARS, tile + 3, OPTION_BAR_SPLIT_TILE + 1, y, 28 - OPTION_BAR_SPLIT_TILE, 1, pal);
            FillBgTilemapBufferRect(BG_BARS, tile + 4, 29, y, 1, 1, pal);
        }
    }

    FillBgTilemapBufferRect(BG_BARS, TILE_FOOTER_LEFT, 0, 14, 1, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_FOOTER_MIDDLE, 1, 14, 28, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_FOOTER_RIGHT, 29, 14, 1, 1, PAL_BAR);
    FillBgTilemapBufferRect(BG_BARS, TILE_BACKGROUND, 0, 15, 30, 5, PAL_BAR);
    CopyBgTilemapBufferToVram(BG_BARS);
}

static void DrawOptionMenuDescriptionFrame(void)
{
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 0, 0, 14, 1, 1, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 1, 1, 14, 28, 1, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 2, 29, 14, 1, 1, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 3, 0, 15, 1, 4, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 4, 1, 15, 28, 4, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 5, 29, 15, 1, 4, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 6, 0, 19, 1, 1, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 7, 1, 19, 28, 1, PAL_FRAME);
    FillBgTilemapBufferRect(BG_FRAME, FRAME_BASE_TILE + 8, 29, 19, 1, 1, PAL_FRAME);
    CopyBgTilemapBufferToVram(BG_FRAME);
}

extern const u8 gText_OptionMenuBw_Desc_GameDifficulty_Standard[];
extern const u8 gText_OptionMenuBw_Desc_GameDifficulty_Hard[];
extern const u8 gText_OptionMenuBw_Desc_GameDifficulty_ExtraHard[];
extern const u8 gText_OptionMenuBw_Desc_LevelCaps_Soft[];
extern const u8 gText_OptionMenuBw_Desc_LevelCaps_Hard[];
extern const u8 gText_OptionMenuBw_Desc_LevelCaps_ExtraHard[];

// Indexed by the option's value; the description follows the highlighted choice
static const u8 *const sGameDifficultyDescriptions[] =
{
    gText_OptionMenuBw_Desc_GameDifficulty_Standard,
    gText_OptionMenuBw_Desc_GameDifficulty_Hard,
    gText_OptionMenuBw_Desc_GameDifficulty_ExtraHard,
};
static const u8 *const sLevelCapsDescriptions[] =
{
    gText_OptionMenuBw_Desc_LevelCaps_Soft,
    gText_OptionMenuBw_Desc_LevelCaps_Hard,
    gText_OptionMenuBw_Desc_LevelCaps_ExtraHard,
};

static const u8 *GetOptionDescription(u8 page, u8 menuItem)
{
    u16 value = GetPageOptions(page)[menuItem];

    if (page == 1 && menuItem == MENUITEM_GAME_DIFFICULTY && value < ARRAY_COUNT(sGameDifficultyDescriptions))
        return sGameDifficultyDescriptions[value];
    if (page == 1 && menuItem == MENUITEM_LEVEL_CAPS && value < ARRAY_COUNT(sLevelCapsDescriptions))
        return sLevelCapsDescriptions[value];
    return GetPageDescriptions(page)[menuItem];
}

static void DrawOptionMenuDescription(void)
{
    FillWindowPixelRect(WIN_TEXT, PIXEL_FILL(0), OPTION_DESC_X, OPTION_DESC_Y, OPTION_DESC_WIDTH, OPTION_DESC_HEIGHT);
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, OPTION_DESC_X, OPTION_DESC_Y, sTextColor_Description, -1,
                                 GetOptionDescription(sOptionMenuPtr->page, sOptionMenuPtr->cursorPos));
}

static void DrawOptionMenuHeader(void);
static void DrawOptionMenuLabel(u8 menuItem);

// A whole page is a few hundred glyphs, which takes the text engine several frames. Drawing
// it in one go froze the menu on every L/R press, so the header and bars go up at once and the rows follow one per frame.
static void ContinueOptionMenuPageDraw(void)
{
    u8 step = sOptionMenuPtr->pageDrawStep;
    u8 rowCount = GetPageItemCount(sOptionMenuPtr->page);

    if (step == 0)
        return;

    if (step == 1)
    {
        DrawOptionMenuHeader();
        OptionMenu_PickSwitchCancel();
        DrawOptionMenuBars();
    }
    else if (step - 2 < rowCount)
    {
        DrawOptionMenuLabel(step - 2);
        BufferOptionMenuString(step - 2);
    }
    else
    {
        DrawOptionMenuDescription();
        step = 0;
    }

    sOptionMenuPtr->pageDrawStep = (step == 0) ? 0 : step + 1;
    CopyWindowToVram(WIN_TEXT, COPYWIN_GFX);
}

void Task_OptionMenu(u8 taskId)
{
    switch (sOptionMenuPtr->loadState)
    {
    case 0:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 0x10, 0, RGB_BLACK);
        OptionMenu_SetVBlankCallback();
        sOptionMenuPtr->loadState++;
        break;
    case 1:
        if (gPaletteFade->active)
            return;
        sOptionMenuPtr->loadState++;
        break;
    case 2:
        if (((bool32)MenuHelpers_CallLinkSomething()) == TRUE)
            break;
        switch (OptionMenu_ProcessInput())
        {
        case 0:
            break;
        case 1:
            sOptionMenuPtr->loadState++;
            break;
        case 2:
            LoadOptionMenuFrameGfx(sOptionMenuPtr->option[MENUITEM_FRAMETYPE]);
            BufferOptionMenuString(sOptionMenuPtr->cursorPos);
            CopyWindowToVram(WIN_TEXT, COPYWIN_GFX);
            break;
        case 3:
            DrawOptionMenuBars();
            DrawOptionMenuDescription();
            CopyWindowToVram(WIN_TEXT, COPYWIN_GFX);
            break;
        case 4:
            BufferOptionMenuString(sOptionMenuPtr->cursorPos);
            DrawOptionMenuDescription();
            CopyWindowToVram(WIN_TEXT, COPYWIN_GFX);
            break;
        case 5: // The page changed, so redraw whichever one is now current
            sOptionMenuPtr->cursorPos = 0;
            sOptionMenuPtr->pageDrawStep = 1;
            break;
        }
        ContinueOptionMenuPageDraw();
        break;
    case 3:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 0x10, RGB_BLACK);
        sOptionMenuPtr->loadState++;
        break;
    case 4:
        if (gPaletteFade->active)
            return;
        sOptionMenuPtr->loadState++;
        break;
    case 5:
        CloseAndSaveOptionMenu(taskId);
        break;
    }
}

extern const u8 EventScript_NotifyLevelCapChange[];

void CloseAndSaveOptionMenu(u8 taskId)
{
    bool8 levelCapChanged;
    bool8 pokemonSelectionChanged;

    FreeAllWindowBuffers();
    gSaveBlock2->optionsTextSpeed = sOptionMenuPtr->option[MENUITEM_TEXTSPEED];
    gSaveBlock2->optionsBattleSceneOff = sOptionMenuPtr->option[MENUITEM_BATTLESCENE];
    gSaveBlock2->optionsBattleStyle = sOptionMenuPtr->option[MENUITEM_BATTLESTYLE];
    gSaveBlock2->optionsSound = sOptionMenuPtr->option[MENUITEM_SOUND];
    gSaveBlock2->optionsButtonMode = sOptionMenuPtr->option[MENUITEM_BUTTONMODE] ? OPTIONS_BUTTON_MODE_L_EQUALS_A : OPTIONS_BUTTON_MODE_AUTO_RUN;
    gSaveBlock2->optionsWindowFrameType = sOptionMenuPtr->option[MENUITEM_FRAMETYPE];
    VarSet(VAR_AUTO_SORT_BAG, sOptionMenuPtr->option_fourthPage[MENUITEM_AUTOSORTBAG]);
    VarSet(VAR_DIFFICULTY_SETTING, sOptionMenuPtr->option_secondPage[MENUITEM_GAME_DIFFICULTY]);
    VarSet(VAR_LEVEL_CAPS, sOptionMenuPtr->option_secondPage[MENUITEM_LEVEL_CAPS]);
    VarSet(VAR_OVERWORLD_SPEED, sOptionMenuPtr->option_thirdPage[MENUITEM_OVERWORLD_SPEED]);
    VarSet(VAR_BATTLE_SPEED, sOptionMenuPtr->option_thirdPage[MENUITEM_BATTLE_SPEED]);
    // Cleanup difficulty / level cap vars to flags
    sOptionMenuPtr->option_secondPage[MENUITEM_GAME_DIFFICULTY] >= OPTIONS_AMETHYST_HARD_DIFFICULTY ? FlagSet(FLAG_HARD_MODE) : FlagClear(FLAG_HARD_MODE);
    sOptionMenuPtr->option_secondPage[MENUITEM_LEVEL_CAPS] >= OPTIONS_AMETHYST_HARD_LEVEL_CAPS ? FlagSet(FLAG_HARD_LEVEL_CAP) : FlagClear(FLAG_HARD_LEVEL_CAP);
    sOptionMenuPtr->option_thirdPage[MENUITEM_SKIP_CUTSCENES] == 1 ? FlagSet(FLAG_SKIP_CUTSCENES) : FlagClear(FLAG_SKIP_CUTSCENES);
    sOptionMenuPtr->option_fourthPage[MENUITEM_SKIP_NICKNAMING] == 1 ? FlagSet(FLAG_DONT_OFFER_NICKNAMES_BATTLE) : FlagClear(FLAG_DONT_OFFER_NICKNAMES_BATTLE);
    sOptionMenuPtr->option_fourthPage[MENUITEM_BALL_SHORTCUT] == 1 ? FlagSet(FLAG_OPTIONS_LAST_USED_BALL) : FlagClear(FLAG_OPTIONS_LAST_USED_BALL);
    sOptionMenuPtr->option_fourthPage[MENUITEM_NURSE_HEALING] == 1 ? FlagSet(FLAG_OPTIONS_SHORT_NURSE_HEAL) : FlagClear(FLAG_OPTIONS_SHORT_NURSE_HEAL);
    sOptionMenuPtr->option_fifthPage[MENUITEM_SIGN_BOX] == 1 ? FlagSet(FLAG_OPTIONS_PLAIN_SIGN_BOX) : FlagClear(FLAG_OPTIONS_PLAIN_SIGN_BOX);
    sOptionMenuPtr->option_fifthPage[MENUITEM_TEXT_COLOURS] == 1 ? FlagSet(FLAG_OPTIONS_BLACK_TEXT) : FlagClear(FLAG_OPTIONS_BLACK_TEXT);
    sOptionMenuPtr->option_fifthPage[MENUITEM_SPRITE_TINTS] == 1 ? FlagSet(FLAG_OPTIONS_SPRITE_TINTS) : FlagClear(FLAG_OPTIONS_SPRITE_TINTS);
    sOptionMenuPtr->option_thirdPage[MENUITEM_SKIP_BATTLE_INTRO] == 1 ? FlagSet(FLAG_OPTIONS_SKIP_BATTLE_INTRO_SLIDE) : FlagClear(FLAG_OPTIONS_SKIP_BATTLE_INTRO_SLIDE);
    sOptionMenuPtr->option_fifthPage[MENUITEM_LOW_HEALTH_MUSIC] == 1 ? FlagClear(FLAG_OPTIONS_LOW_HEALTH_MUSIC_OFF) : FlagSet(FLAG_OPTIONS_LOW_HEALTH_MUSIC_OFF);
    sOptionMenuPtr->option_fifthPage[MENUITEM_HOF_MEGAS] == 1 ? FlagClear(FLAG_OPTIONS_HOF_MEGAS_OFF) : FlagSet(FLAG_OPTIONS_HOF_MEGAS_OFF);
    sOptionMenuPtr->option_fifthPage[MENUITEM_FOLLOWER_POKEMON] == 1 ? FlagClear(FLAG_OPTIONS_FOLLOWER_POKEMON_OFF) : FlagSet(FLAG_OPTIONS_FOLLOWER_POKEMON_OFF);
    sOptionMenuPtr->option_fourthPage[MENUITEM_INSTANT_HMS] == 1 ? FlagSet(FLAG_OPTIONS_INSTANT_HMS) : FlagClear(FLAG_OPTIONS_INSTANT_HMS);
    sOptionMenuPtr->option_secondPage[MENUITEM_AFFECTION_EXP] == 1 ? FlagClear(FLAG_OPTIONS_AFFECTION_EXP_OFF) : FlagSet(FLAG_OPTIONS_AFFECTION_EXP_OFF);
    if (FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS_OPTION_SHOWN))
        sOptionMenuPtr->option_secondPage[MENUITEM_WILD_ENCOUNTERS] == 1 ? FlagSet(FLAG_DIVERGENT_WILD_ENCOUNTERS) : FlagClear(FLAG_DIVERGENT_WILD_ENCOUNTERS);

    levelCapChanged = (VarGet(VAR_TEMP_2) != VarGet(VAR_LEVEL_CAPS));
    pokemonSelectionChanged = (FlagGet(FLAG_TEMP_C) != FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS));

    if (levelCapChanged)
    {
        // Set up the script before switching callbacks. CB2_ReturnToFieldContinueScript
        // will call ScriptContext2_Enable() after field init, which picks up the script
        // we've placed here. This mirrors how the underground mining game returns to a
        // running script: the script pointer survives the callback transition.
        ScriptContext1_SetupScript(EventScript_NotifyLevelCapChange);
        gFieldCallback = FieldCB_DefaultWarpExit;
        SetMainCallback2(CB2_ReturnToFieldContinueScript);
    }
    else
    {
        gFieldCallback = FieldCB_DefaultWarpExit;
        SetMainCallback2(gMain.savedCallback);
    }

    if (pokemonSelectionChanged)
    {
        // Mega Stones
        FlagClear(FLAG_HIDE_MIMMETT_JUNGLE_VENUSAURITE);
        FlagClear(FLAG_HIDE_HESSON_PASS_BF1_CHARIZARDITE_X);
        FlagClear(FLAG_HIDE_CARNELIDGE_VOLCANO_OVERWORLD_CHARIZARDITE_Y);
        FlagClear(FLAG_HIDE_ROUTE_6_BLASTOISINITE);
        FlagClear(FLAG_HIDE_ROUTE9_SCEPTILITE);
        FlagClear(FLAG_HIDE_SCALDING_SPA_BLAZIKENITE);
        FlagClear(FLAG_HIDE_ROUTE8_SWAMPERTITE);
        FlagClear(FLAG_HIDE_HELEO_RANCH_AMPHAROSITE_OR_PIDGEOTITE);
        FlagClear(FLAG_HIDE_FORGOTTEN_MANSE_1F_SABLENITE_OR_BANETTITE);
        FlagClear(FLAG_HIDE_ROUTE10_LOPUNNITE_OR_MANECTITE);
        FlagClear(FLAG_HIDE_ROUTE11_SOUTH_MAWILITE_OR_MEDICHAMITE);
        FlagClear(FLAG_HIDE_RUBARR_DESERT_BF1_GARCHOMPITE_OR_AERODACTYLITE);
        FlagClear(FLAG_HIDE_TORMA_CAVE_BF1_GLALITITE_OR_STEELIXITE);
        FlagClear(FLAG_HIDE_DAIMYN_FACTORY_OVERWORLD_LUCARIONITE_OR_METAGROSSITE);
        FlagClear(FLAG_HIDE_PERADON_FOREST_HERACRONITE_OR_PINSIRITE);
        FlagClear(FLAG_HIDE_ROUTE_12_WEST_SLOWBRONITE_OR_ABOMASITE);
        FlagClear(FLAG_HIDE_ROUTE16_SHARPEDONITE_OR_SALAMENCITE);
        FlagClear(FLAG_HIDE_ROUTE18_GALLADITE_OR_ABSOLITE);
        FlagClear(FLAG_HIDE_ROUTE20_KANGASKHANITE_OR_SCIZORITE);
        FlagClear(FLAG_HIDE_UTEYAN_RUINS_GARDEVOIRITE_OR_ALAKAZITE);

        // Give story mega stones (Houndoominite / Tyranitarite) if past carnelidge volcano and swapping, and they aren't in the bag
        if (FlagGet(FLAG_COMPLETED_CARNELIDGE_VOLCANO_STORY))
        {
            if (FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS))
            {
                if (!CheckBagHasItem(ITEM_TYRANITARITE, 1))
                    AddBagItem(ITEM_TYRANITARITE, 1);
            }
            else
            {
                if (!CheckBagHasItem(ITEM_HOUNDOOMINITE, 1))
                    AddBagItem(ITEM_HOUNDOOMINITE, 1);

                }
            }

        /*
            Beedrillnite, Aggronite, Cameruptite, Altarianite, and Audinite are Divergent-only and are hidden in
            overworld.c, so they are hidden in historic saves in standard mode
        */
        if (FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS))
        {
            // Reenable Divergent-only mode stones
            FlagClear(FLAG_ROUTE11_NORTH_BEEDRILLITE);
            FlagClear(FLAG_ROUTE20CAVE_AGGRONITE);
            FlagClear(FLAG_ROUTE13_CAMERUPTITE);
            FlagClear(FLAG_ROUTE19_ALTARIANITE);
            FlagClear(FLAG_ROUTE16_AUDINITE);
        }

        // Only restore Gyaradosite/Gengarite when Pluto HQ is completed
        if (VarGet(VAR_MAP_SCENE_PLUTO_HQ_EVENTS) >= 4) // Pluto HQ complete
            FlagClear(FLAG_HIDE_PLUTO_HQ_GYARADOSITE_OR_GENGARITE);

        // Held Items & Key Items
        FlagClear(FLAG_HIDE_ROUTE_7_STICK_OR_SACHET);
        FlagClear(FLAG_HIDE_ROUTE11_NORTH_REAPER_CLOTH_OR_DUBIOUS_DISC);
        FlagClear(FLAG_HIDE_DAIMYN_FACTORY_RUSTED_DATA_OR_DRIVES);
        FlagClear(FLAG_HIDE_UTEYAN_RUINS_RED_ORB_OR_PRISON_BOTTLE);
        FlagClear(FLAG_HIDE_UTEYAN_RUINS_BLUE_ORB_OR_REVEAL_GLASS);

        // Ultra Space evolution items. The items specific to the mode not selected are hidden via the postrelease fixes in overworld.c
        FlagClear(FLAG_HIDE_ULTRA_BADLANDS_PEAT_BLOCK);
        FlagClear(FLAG_HIDE_ULTRA_ARCHIPELAGO_DEEP_SEA_TOOTH);
        FlagClear(FLAG_HIDE_ULTRA_ARCHIPELAGO_DEEP_SEA_SCALE);
        FlagClear(FLAG_HIDE_ULTRA_CITY_WHIPPED_DREAM);

        // Route Experts battle again for the new mode's team and stone
        ResetRouteExpertsForModeSwitch();

        // Trades
        FlagClear(FLAG_DID_COSMO_OR_TOMMY_TRADE);
        FlagClear(FLAG_DID_STARTER_BASED_TRADE);
        FlagClear(FLAG_DID_BORIS_OR_TINA_TRADE);

        // Restore legendaries
        FlagClear(FLAG_HIDE_SHAYMIN); // Xerneas in divergent
        FlagClear(FLAG_HIDE_KYOGRE); // Lugia in divergent
        FlagClear(FLAG_HIDE_GROUDON); // Hoopa in divergent
        FlagClear(FLAG_HIDE_VOLCANION); // Heatran in divergent
        FlagClear(FLAG_HIDE_GLASTRIER); // Spectrier in divergent
        FlagClear(FLAG_HIDE_DAIMYN_FACTORY_MELTAN); // Genesect in divergent
        FlagClear(FLAG_CAUGHT_DARKRAI); // n/a in standard (slot is Melmetal)

        if (FlagGet(FLAG_COMPLETED_CARNELIDGE_VOLCANO_STORY))
            FlagClear(FLAG_HIDE_JIRACHI_ON_CARNELIDGE_VOLCANO_ON_BY_DEFAULT); // Jirachi in both
    }

    SetPokemonCryStereo(gSaveBlock2->optionsSound);
    FREE_AND_SET_NULL(sOptionMenuPtr);
    DestroyTask(taskId);
}

void CB2_OptionMenu(void)
{
    u8 i, state;
    state = sOptionMenuPtr->state;
    switch (state)
    {
    case 0:
        OptionMenu_InitCallbacks();
        break;
    case 1:
        InitOptionMenuBwBg();
        break;
    case 2:
        OptionMenu_ResetSpriteData();
        break;
    case 3:
        if (LoadOptionMenuPalette() != TRUE)
            return;
        break;
    case 4:
        DrawOptionMenuDescriptionFrame();
        break;
    case 5:
        DrawOptionMenuBars();
        break;
    case 6:
        LoadOptionMenuItemNames();
        break;
    case 7:
        for (i = 0; i < MENUITEM_COUNT; i++)
            BufferOptionMenuString(i);
        break;
    case 8:
        DrawOptionMenuDescription();
        break;
    case 9:
        OptionMenu_PickSwitchCancel();
        PutWindowTilemap(WIN_TEXT);
        CopyWindowToVram(WIN_TEXT, COPYWIN_BOTH);
        break;
    default:
        SetOptionMenuTask();
		break;
    }
    sOptionMenuPtr->state++;
}

static void PrintOptionChoice(const u8 *text, u8 x, u8 y, bool8 chosen)
{
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, x, y, chosen ? sTextColor_Chosen : sTextColor_NotChosen, -1, text);
}

// Draws one row's value. Every choice is shown, BW style, when they fit beside each other;
// otherwise only the current one is shown between arrows.
void BufferOptionMenuString(u8 selection)
{
    u8 str[20];
    u8 buf[12];
    u8 x, y, page;
    u16 i, count, current, totalWidth;
    const u8 *const *choices;

    page = sOptionMenuPtr->page;
    if (IsPageRowHidden(page, selection))
        return;

    y = GetRowTextY(selection);
    FillWindowPixelRect(WIN_TEXT, PIXEL_FILL(0), OPTION_VALUE_X, y - 1, OPTION_VALUE_END - OPTION_VALUE_X, OPTION_ROW_HEIGHT);

    if (page == 0 && selection == MENUITEM_FRAMETYPE)
    {
        StringCopy(str, gText_FrameType);
        ConvertIntToDecimalStringN(buf, sOptionMenuPtr->option[selection] + 1, 1, 2);
        StringAppendN(str, buf, 3);
        PrintOptionChoice(str, OPTION_VALUE_X, y, TRUE);
        return;
    }

    choices = GetPageItemChoices(page)[selection];
    count = GetPageItemCounts(page)[selection];
    current = GetPageOptions(page)[selection];

    for (i = 0, totalWidth = 0; i < count; i++)
        totalWidth += GetStringWidth(OPTION_FONT, choices[i], 0);
    totalWidth += (count - 1) * OPTION_CHOICE_GAP;

    if (totalWidth <= OPTION_VALUE_END - OPTION_VALUE_X)
    {
        for (i = 0, x = OPTION_VALUE_X; i < count; i++)
        {
            PrintOptionChoice(choices[i], x, y, i == current);
            x += GetStringWidth(OPTION_FONT, choices[i], 0) + OPTION_CHOICE_GAP;
        }
    }
    else
    {
        x = OPTION_VALUE_X;
        PrintOptionChoice(sText_ArrowLeft, x, y, FALSE);
        x += GetStringWidth(OPTION_FONT, sText_ArrowLeft, 0) + 2;
        PrintOptionChoice(choices[current], x, y, TRUE);
        x += GetStringWidth(OPTION_FONT, choices[current], 0) + 2;
        PrintOptionChoice(sText_ArrowRight, x, y, FALSE);
    }
}

u8 OptionMenu_ProcessInput(void)
{
    u8 page = sOptionMenuPtr->page;
    u16* options = GetPageOptions(page);
    const u16* counts = GetPageItemCounts(page);
    u8 cursorPos = sOptionMenuPtr->cursorPos;
    u8 lastItem = GetPageItemCount(page) - 1;

    if (JOY_REPT(DPAD_RIGHT))
    {
        if (options[cursorPos] == counts[cursorPos] - 1)
            options[cursorPos] = 0;
        else
            options[cursorPos]++;

        return (page == 0 && cursorPos == MENUITEM_FRAMETYPE) ? 2 : 4;
    }
    else if (JOY_REPT(DPAD_LEFT))
    {
        if (options[cursorPos] == 0)
            options[cursorPos] = counts[cursorPos] - 1;
        else
            options[cursorPos]--;

        return (page == 0 && cursorPos == MENUITEM_FRAMETYPE) ? 2 : 4;
    }
    else if (JOY_REPT(DPAD_UP))
    {
        if (cursorPos == 0)
            sOptionMenuPtr->cursorPos = lastItem;
        else
            sOptionMenuPtr->cursorPos--;

        if (IsPageRowHidden(page, sOptionMenuPtr->cursorPos))
            sOptionMenuPtr->cursorPos--;
        return 3;
    }
    else if (JOY_REPT(DPAD_DOWN))
    {
        if (cursorPos == lastItem)
            sOptionMenuPtr->cursorPos = 0;
        else
            sOptionMenuPtr->cursorPos++;

        if (IsPageRowHidden(page, sOptionMenuPtr->cursorPos))
            sOptionMenuPtr->cursorPos = (sOptionMenuPtr->cursorPos == lastItem) ? 0 : sOptionMenuPtr->cursorPos + 1;
        return 3;
    }
    else if (JOY_NEW(R_BUTTON))
    {
        sOptionMenuPtr->page = (page + 1) % OPTION_MENU_PAGE_COUNT;
        PlaySE(SE_SELECT);
        return 5;
    }
    else if (JOY_NEW(L_BUTTON))
    {
        sOptionMenuPtr->page = (page + OPTION_MENU_PAGE_COUNT - 1) % OPTION_MENU_PAGE_COUNT;
        PlaySE(SE_SELECT);
        return 5;
    }
    else if (JOY_NEW(B_BUTTON) || JOY_NEW(A_BUTTON))
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

bool8 LoadOptionMenuPalette(void)
{
    switch (sOptionMenuPtr->loadPaletteState)
    {
    case 0:
        LoadBgTiles(BG_BARS, sOptionMenuBwTiles, sizeof(sOptionMenuBwTiles), 0);
        break;
    case 1:
        LoadOptionMenuFrameGfx(sOptionMenuPtr->option[MENUITEM_FRAMETYPE]);
        break;
    case 2:
        LoadPalette(sOptionMenuBwTextPal, PAL_TEXT * 0x10, sizeof(sOptionMenuBwTextPal));
        LoadPalette(sOptionMenuBwBarPal, PAL_BAR * 0x10, sizeof(sOptionMenuBwBarPal));
        LoadPalette(sOptionMenuBwBarSelectedPal, PAL_BAR_SELECTED * 0x10, sizeof(sOptionMenuBwBarSelectedPal));
        break;
    default:
        return TRUE;
    }
    sOptionMenuPtr->loadPaletteState++;
    return FALSE;
}

extern const u8 gText_OptionMenuBw_Title[];
extern const u8 gText_OptionMenuBw_Save[];

// Clears the whole text window, so everything else on it must be drawn after this
static void DrawOptionMenuHeader(void)
{
    FillWindowPixelBuffer(WIN_TEXT, PIXEL_FILL(0));
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, OPTION_LABEL_X, 1, sTextColor_Header, -1, gText_OptionMenuBw_Title);
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, OPTION_SAVE_TEXT_X, 1, sTextColor_Header, -1, gText_OptionMenuBw_Save);
}

static void DrawOptionMenuLabel(u8 menuItem)
{
    u8 page = sOptionMenuPtr->page;

    if (IsPageRowHidden(page, menuItem))
        return;
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, OPTION_LABEL_X, GetRowTextY(menuItem), sTextColor_Label, -1,
                                 GetPageItemNames(page)[menuItem]);
}

void LoadOptionMenuItemNames(void)
{
    u8 i;

    DrawOptionMenuHeader();
    for (i = 0; i < GetPageItemCount(sOptionMenuPtr->page); i++)
        DrawOptionMenuLabel(i);
}

extern const u8 gText_OptionMenuBw_Page1[];
extern const u8 gText_OptionMenuBw_Page2[];
extern const u8 gText_OptionMenuBw_Page3[];
extern const u8 gText_OptionMenuBw_Page4[];
extern const u8 gText_OptionMenuBw_Page5[];

static const u8 *const sPageIndicatorTexts[OPTION_MENU_PAGE_COUNT] =
{
    gText_OptionMenuBw_Page1,
    gText_OptionMenuBw_Page2,
    gText_OptionMenuBw_Page3,
    gText_OptionMenuBw_Page4,
    gText_OptionMenuBw_Page5,
};

extern const u8 gText_OptionMenuBw_PromptL[];
extern const u8 gText_OptionMenuBw_PromptR[];

#define OPTION_HEADER_PROMPT_GAP 4

// The page name sits in a slot as wide as the widest name, so the L/R prompts never move
// between pages. The prompt/slot/prompt group is centred between the title and the A icon.
void OptionMenu_PickSwitchCancel(void)
{
    const u8 *text = sPageIndicatorTexts[sOptionMenuPtr->page];
    s32 slotWidth = 0, groupWidth, promptLWidth, promptRWidth, titleEnd, leftX, slotX;
    u8 i;

    for (i = 0; i < OPTION_MENU_PAGE_COUNT; i++)
    {
        s32 width = GetStringWidth(OPTION_FONT, sPageIndicatorTexts[i], 0);
        if (width > slotWidth)
            slotWidth = width;
    }

    promptLWidth = GetStringWidth(OPTION_FONT, gText_OptionMenuBw_PromptL, 0);
    promptRWidth = GetStringWidth(OPTION_FONT, gText_OptionMenuBw_PromptR, 0);
    groupWidth = promptLWidth + OPTION_HEADER_PROMPT_GAP + slotWidth + OPTION_HEADER_PROMPT_GAP + promptRWidth;
    titleEnd = OPTION_LABEL_X + GetStringWidth(OPTION_FONT, gText_OptionMenuBw_Title, 0);
    leftX = (titleEnd + OPTION_A_ICON_TILE * 8) / 2 - groupWidth / 2;
    slotX = leftX + promptLWidth + OPTION_HEADER_PROMPT_GAP;

    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, leftX, 1, sTextColor_Header, -1, gText_OptionMenuBw_PromptL);
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, slotX + (slotWidth - GetStringWidth(OPTION_FONT, text, 0)) / 2, 1, sTextColor_Header, -1, text);
    AddTextPrinterParameterized3(WIN_TEXT, OPTION_FONT, slotX + slotWidth + OPTION_HEADER_PROMPT_GAP, 1, sTextColor_Header, -1, gText_OptionMenuBw_PromptR);
}
