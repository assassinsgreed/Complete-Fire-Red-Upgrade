#include "defines.h"
#include "defines_battle.h"
#include "../include/bg.h"
#include "../include/battle_anim.h"
#include "../include/dma3.h"
#include "../include/event_data.h"
#include "../include/item.h"
#include "../include/item_icon.h"
#include "../include/m4a.h"
#include "../include/menu.h"
#include "../include/pokemon_icon.h"
#include "../include/string_util.h"
#include "../include/constants/items.h"
#include "../include/constants/songs.h"

#include "../include/new/battle_indicators.h"
#include "../include/new/battle_util.h"
#include "../include/new/catching.h"
#include "../include/new/dexnav.h"
#include "../include/new/dynamax.h"
#include "../include/new/frontier.h"
#include "../include/new/item.h"
#include "../include/new/mega.h"
#include "../include/new/move_menu.h"
#include "../include/new/multi.h"
#include "../include/new/set_z_effect.h"
#include "../include/new/util.h"

/*
move_menu.c
	Functions for handling various battle UI add-ons

tables:
	sTypeIconPositions
	sTypeIconPicTable
	sIgnoredTriggerColours
*/

extern const u8 Mega_IndicatorTiles[];
extern const u8 Alpha_IndicatorTiles[];
extern const u8 Omega_IndicatorTiles[];
extern const u8 Ultra_IndicatorTiles[];
extern const u16 Mega_IndicatorPal[];
extern const u8 Dynamax_IndicatorTiles[];
extern const u8 Mega_TriggerTiles[];
extern const u8 Ultra_TriggerTiles[];
extern const u16 Mega_TriggerPal[];
extern const u16 Ultra_TriggerPal[];
extern const u8 Z_Move_TriggerTiles[];
extern const u16 Z_Move_TriggerPal[];
extern const u8 Dynamax_TriggerTiles[]; //For some reason this doesn't work
extern const u16 Dynamax_TriggerPal[];
extern const u8 Raid_ShieldTiles[];
extern const u8 Last_Ball_TriggerTiles[];
extern const u16 Last_Ball_TriggerPal[];
extern const u8 TeamPreviewTriggerTiles[];
extern const u16 TeamPreviewTriggerPal[];
extern const u8 CamomonsTypeIconsTiles[];
extern const u8 CamomonsTypeIcons2Tiles[];
extern const u16 CamomonsTypeIconsPal[];
extern const u16 CamomonsTypeIcons2Pal[];
extern const u8 TeamPreviewInBattleBgTiles[];
extern const u8 TeamPreviewInBattleBgMap[];
extern const u8 TeamPreviewFaintedMonIconTiles[];
extern const u8 TeamPreviewStatusIconsTiles[];
extern const u8 SwSh_Type_IconsTiles[];
extern const u8 StatusGfx_PartyMenu_CustomTiles[];
extern const u8 RaidBattleCursorTiles[];
extern const u8 RaidBattleCursorPal[];
extern const struct MoveMenuInfoIcon gMoveMenuInfoIcons[];
extern const struct SpritePalette gHealthbarPals[]; //[1] is the battle HP bar's (tag 0xD704)

extern const u8 gText_EmptyString[];
extern const u8 gText_TeamPreviewLv[];
extern const u8 gText_TeamPreviewHp[];
extern const u8 gText_TeamPreviewUnknownMon[];
extern const u8 gText_TeamPreviewStatUp[];
extern const u8 gText_TeamPreviewStatDown[];
extern const u8 gText_TeamPreviewStatAll[];
extern const u8 gText_TeamPreviewStatAtk[];
extern const u8 gText_TeamPreviewStatDef[];
extern const u8 gText_TeamPreviewStatSpA[];
extern const u8 gText_TeamPreviewStatSpD[];
extern const u8 gText_TeamPreviewStatSpe[];
extern const u8 gText_TeamPreviewStatAcc[];
extern const u8 gText_TeamPreviewStatEva[];
extern const u8 gText_TeamPreviewDynamaxed[];
extern const u8 gText_TeamPreviewSubstitute[];
extern const u8 gText_TeamPreviewPerish[];
extern const u8 gText_TeamPreviewConfused[];
extern const u8 gText_TeamPreviewTaunted[];
extern const u8 gText_TeamPreviewEncored[];
extern const u8 gText_TeamPreviewInLove[];
extern const u8 gText_TeamPreviewSeeded[];
extern const u8 gText_TeamPreviewCursed[];
extern const u8 gText_TeamPreviewDrowsy[];
extern const u8 gText_TeamPreviewTrapped[];
extern const u8 gText_TeamPreviewNoItem[];

extern const struct SpriteTemplate gHeldItemTemplate;
extern const struct SpriteSheet gHeldItemSpriteSheet;
extern const struct SpritePalette gHeldItemSpritePalette;

static bool8 IsIgnoredTriggerColour(u16 colour);
static struct Sprite* GetHealthboxSprite(u8 bank);
static u16 ConvertColorToGrayscale(u16 colour);
static u16 LightUpTriggerSymbol(u16 clra);
static void SpriteCB_MegaTrigger(struct Sprite* self);
static void SpriteCB_MegaIndicator(struct Sprite* self);
static void SpriteCB_ZTrigger(struct Sprite* self);
static void SpriteCB_DynamaxTrigger(struct Sprite* self);
static void SpriteCB_LastBallTrigger(struct Sprite* self);
static void SpriteCB_TeamPreviewTrigger(struct Sprite* self);
static void SpriteCB_RaidShield(struct Sprite* sprite);
static void SpriteCB_CamomonsTypeIcon(struct Sprite* sprite);
static void SpriteCB_ShinyIndicator(struct Sprite* self);
static void DestroyMegaTriggers(struct Sprite* sprite);
static void DestroyZTrigger(struct Sprite* sprite);
static void DestroyDynamaxTrigger(struct Sprite* sprite);
static void DestroyLastBallTrigger(struct Sprite* sprite);
static void DestroyLastBallTriggerBall(struct Sprite* sprite);
static void DestroyTeamPreviewTrigger(struct Sprite* sprite);
static void DestroyTypeIcon(struct Sprite* sprite);

enum MegaGraphicsTags
{
	GFX_TAG_MEGA_INDICATOR = 0xFDF0,
	GFX_TAG_ALPHA_INDICATOR,
	GFX_TAG_OMEGA_INDICATOR,
	GFX_TAG_ULTRA_INDICATOR,
	GFX_TAG_MEGA_TRIGGER,
	GFX_TAG_ULTRA_TRIGGER,
	GFX_TAG_Z_TRIGGER,
	GFX_TAG_DYNAMAX_INDICATOR,
	GFX_TAG_DYNAMAX_TRIGGER,
	GFX_TAG_RAID_SHIELD,
	GFX_TAG_LAST_BALL_TRIGGER,
	GFX_TAG_LAST_BALL_TRIGGER_BALL,
	GFX_TAG_TEAM_PREVIEW_TRIGGER,
	GFX_TAG_FAINTED_TEAM_PREVIEW_ICON,
	GFX_TAG_TEAM_PREVIEW_STATUS_ICON,
	GFX_TAG_SHINY_INDICATOR,
	GFX_TAG_TEAM_PREVIEW_STATUS_BADGE,
	GFX_TAG_TEAM_PREVIEW_CURSOR,
};

enum
{
	MegaTriggerNothing,
	MegaTriggerLightUp,
	MegaTriggerNormalColour,
	MegaTriggerGrayscale,
};

static const struct Coords16 sTypeIconPositions[][/*IS_SINGLE_BATTLE*/2] =
{
#ifndef UNBOUND //MODIFY THIS
	[B_POSITION_PLAYER_LEFT] =
	{
		[TRUE] = {210, 80}, 	//Single Battle
		[FALSE] = {142, 71},	//Double Battle
	},
	[B_POSITION_OPPONENT_LEFT] =
	{
		[TRUE] = {89, 22}, 		//Single Battle
		[FALSE] = {103, 15},	//Double Battle
	},
	[B_POSITION_PLAYER_RIGHT] =
	{
		[FALSE] = {154, 97},	//Double Battle
	},
	[B_POSITION_OPPONENT_RIGHT] =
	{
		[FALSE] = {91, 40},		//Double Battle
	},
#else //For Pokemon Unbound
	[B_POSITION_PLAYER_LEFT] =
	{
		[TRUE] = {224, 86}, 	//Single Battle
		[FALSE] = {141, 70},	//Double Battle
	},
	[B_POSITION_OPPONENT_LEFT] =
	{
		[TRUE] = {19, 26}, 		//Single Battle
		[FALSE] = {100, 15},		//Double Battle
	},
	[B_POSITION_PLAYER_RIGHT] =
	{
		[FALSE] = {153, 96},	//Double Battle
	},
	[B_POSITION_OPPONENT_RIGHT] =
	{
		[FALSE] = {88, 40},		//Double Battle
	},
#endif
};

static const struct CompressedSpriteSheet sMegaIndicatorSpriteSheet = {Mega_IndicatorTiles, (8 * 8) / 2, GFX_TAG_MEGA_INDICATOR};
static const struct CompressedSpriteSheet sAlphaIndicatorSpriteSheet = {Alpha_IndicatorTiles, (8 * 8) / 2, GFX_TAG_ALPHA_INDICATOR};
static const struct CompressedSpriteSheet sOmegaIndicatorSpriteSheet = {Omega_IndicatorTiles, (8 * 8) / 2, GFX_TAG_OMEGA_INDICATOR};
static const struct CompressedSpriteSheet sUltraIndicatorSpriteSheet = {Ultra_IndicatorTiles, (8 * 8) / 2, GFX_TAG_ULTRA_INDICATOR};
static const struct SpritePalette sMegaIndicatorPalette = {Mega_IndicatorPal, GFX_TAG_MEGA_INDICATOR};

static const struct CompressedSpriteSheet sMegaTriggerSpriteSheet = {Mega_TriggerTiles, (32 * 32) / 2, GFX_TAG_MEGA_TRIGGER};
static const struct SpritePalette sMegaTriggerPalette = {Mega_TriggerPal, GFX_TAG_MEGA_TRIGGER};

static const struct CompressedSpriteSheet sUltraTriggerSpriteSheet = {Ultra_TriggerTiles, (32 * 32) / 2, GFX_TAG_ULTRA_TRIGGER};
static const struct SpritePalette sUltraTriggerPalette = {Ultra_TriggerPal, GFX_TAG_ULTRA_TRIGGER};

static const struct CompressedSpriteSheet sZTriggerSpriteSheet = {Z_Move_TriggerTiles, (32 * 32) / 2, GFX_TAG_Z_TRIGGER};
static const struct SpritePalette sZTriggerPalette = {Z_Move_TriggerPal, GFX_TAG_Z_TRIGGER};

static const struct CompressedSpriteSheet sDynamaxIndicatorSpriteSheet = {Dynamax_IndicatorTiles, (8 * 8) / 2, GFX_TAG_DYNAMAX_INDICATOR};
static const struct CompressedSpriteSheet sDynamaxTriggerSpriteSheet = {Dynamax_TriggerTiles, (32 * 32) / 2, GFX_TAG_DYNAMAX_TRIGGER};
static const struct SpritePalette sDynamaxTriggerPalette = {Dynamax_TriggerPal, GFX_TAG_DYNAMAX_TRIGGER};
static const struct CompressedSpriteSheet sRaidShieldSpriteSheet = {Raid_ShieldTiles, (16 * 8) / 2, GFX_TAG_RAID_SHIELD};

static const struct CompressedSpriteSheet sLastBallTriggerSpriteSheet = {Last_Ball_TriggerTiles, (32 * 32) / 2, GFX_TAG_LAST_BALL_TRIGGER};
//static const struct SpritePalette sLastBallTriggerPalette = {Last_Ball_TriggerPal, GFX_TAG_LAST_BALL_TRIGGER};

static const struct CompressedSpriteSheet sTeamPreviewTriggerSpriteSheet = {TeamPreviewTriggerTiles, (32 * 32) / 2, GFX_TAG_TEAM_PREVIEW_TRIGGER};
//static const struct SpritePalette sTeamPreviewTriggerPalette = {TeamPreviewTriggerPal, GFX_TAG_TEAM_PREVIEW_TRIGGER};

static const struct CompressedSpriteSheet sTeamPreviewFaintedMonIconSpriteSheet = {TeamPreviewFaintedMonIconTiles, (32 * 32) / 2, GFX_TAG_FAINTED_TEAM_PREVIEW_ICON};

static const struct CompressedSpriteSheet sTeamPreviewStatusIconsSpriteSheet = {TeamPreviewStatusIconsTiles, (8 * 8 * 6) / 2, GFX_TAG_TEAM_PREVIEW_STATUS_ICON};

//The party menu's status symbols: eight 32x8 frames
static const struct CompressedSpriteSheet sTeamPreviewStatusBadgeSpriteSheet = {StatusGfx_PartyMenu_CustomTiles, (32 * 8 * 8) / 2, GFX_TAG_TEAM_PREVIEW_STATUS_BADGE};
//Only the tiles were replaced, so the vanilla party menu palette (gStatusPal_Icons, LZ-compressed) still matches them
static const struct CompressedSpritePalette sTeamPreviewStatusBadgeSpritePalette = {(const u8*) 0x08E830A4, GFX_TAG_TEAM_PREVIEW_STATUS_BADGE};
//The raid intro's right-pointing arrow
static const struct CompressedSpriteSheet sTeamPreviewCursorSpriteSheet = {RaidBattleCursorTiles, (32 * 32) / 2, GFX_TAG_TEAM_PREVIEW_CURSOR};
static const struct CompressedSpritePalette sTeamPreviewCursorSpritePalette = {RaidBattleCursorPal, GFX_TAG_TEAM_PREVIEW_CURSOR};

static const struct SpritePalette sTypeIconPalTemplate = {CamomonsTypeIconsPal, TYPE_ICON_TAG};
static const struct SpritePalette sTypeIconPalTemplate2 = {CamomonsTypeIcons2Pal, TYPE_ICON_TAG_2};

static const struct OamData sIndicatorOam =
{
	.affineMode = ST_OAM_AFFINE_OFF,
	.objMode = ST_OAM_OBJ_NORMAL,
	.shape = SPRITE_SHAPE(8x8),
	.size = SPRITE_SIZE(8x8),
	.priority = 0, //Above sprites
};

static const struct OamData sTriggerOam =
{
	.affineMode = ST_OAM_AFFINE_OFF,
	.objMode = ST_OAM_OBJ_NORMAL,
	.shape = SPRITE_SHAPE(32x32),
	.size = SPRITE_SIZE(32x32),
	.priority = 1, //Above Pokemon sprites
};

static const struct OamData sRaidShieldOam =
{
	.affineMode = ST_OAM_AFFINE_DOUBLE,
	.objMode = ST_OAM_OBJ_NORMAL,
	.shape = SPRITE_SHAPE(16x8),
	.size = SPRITE_SIZE(16x8),
	.priority = 0, //Above health bar
};

static const struct OamData sTypeIconOAM =
{
	.affineMode = ST_OAM_AFFINE_OFF,
	.objMode = ST_OAM_OBJ_NORMAL,
	.shape = SPRITE_SHAPE(8x16),
	.size = SPRITE_SIZE(8x16),
	.priority = 1, //Same level as health bar
};


#define type_icon_frame(ptr, frame) {.data = (u8 *)ptr + (1 * 2 * frame * 32), .size = 1 * 2 * 32}
static const struct SpriteFrameImage sTypeIconPicTable[] =
{
	[TYPE_NORMAL] =		type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_NORMAL),
	[TYPE_FIGHTING] =	type_icon_frame(CamomonsTypeIconsTiles, TYPE_FIGHTING),
	[TYPE_FLYING] =		type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_FLYING),
	[TYPE_POISON] =		type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_POISON),
	[TYPE_GROUND] =		type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_GROUND),
	[TYPE_ROCK] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_ROCK),
	[TYPE_BUG] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_BUG),
	[TYPE_GHOST] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_GHOST),
	[TYPE_STEEL] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_STEEL),
	[TYPE_MYSTERY] =	type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_MYSTERY),
	[TYPE_FIRE] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_FIRE),
	[TYPE_WATER] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_WATER),
	[TYPE_GRASS] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_GRASS),
	[TYPE_ELECTRIC] =	type_icon_frame(CamomonsTypeIconsTiles, TYPE_ELECTRIC),
	[TYPE_PSYCHIC] =	type_icon_frame(CamomonsTypeIconsTiles, TYPE_PSYCHIC),
	[TYPE_ICE] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_ICE),
	[TYPE_DRAGON] =		type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_DRAGON),
	[TYPE_DARK] =		type_icon_frame(CamomonsTypeIconsTiles, TYPE_DARK),
	[0x12] =			type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_MYSTERY),
	[TYPE_ROOSTLESS] = 	type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_MYSTERY),
	[TYPE_BLANK] = 		type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_MYSTERY),
	[0x15] = 			type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_MYSTERY),
	[0x16] = 			type_icon_frame(CamomonsTypeIcons2Tiles, TYPE_MYSTERY),
	[TYPE_FAIRY] = 		type_icon_frame(CamomonsTypeIconsTiles, TYPE_FAIRY),
};

static const union AffineAnimCmd sSpriteAffineAnim_RaidShieldCreate[] =
{
	AFFINEANIMCMD_FRAME(32, 32, 0, 4), //Double in size
	AFFINEANIMCMD_FRAME(-8, -8, 0, 16), //Shrink into place
	AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sSpriteAffineAnim_RaidShieldDestroy[] =
{
	AFFINEANIMCMD_FRAME(32, 32, 0, 4), //Double in size
	AFFINEANIMCMD_END,
};

static const union AffineAnimCmd* const sSpriteAffineAnimTable_RaidShield[] =
{
	sSpriteAffineAnim_RaidShieldCreate,
	sSpriteAffineAnim_RaidShieldDestroy,
};

// Tiles for the shiny indicator, drawn at half the size seen in the Summary screen.
static const u32 sShinyIndicatorTiles[] =
{
	0x00001000, 0x00111110, 0x00011100, 0x00010100,
	0x00000000, 0x00000000, 0x00000000, 0x00000000,
};
static const u16 sShinyIndicatorPal[16] = {0x0000, 0x2B5F};
static const struct SpriteSheet sShinyIndicatorSpriteSheet = {(const u8*) sShinyIndicatorTiles, sizeof(sShinyIndicatorTiles), GFX_TAG_SHINY_INDICATOR};
static const struct SpritePalette sShinyIndicatorPalette = {sShinyIndicatorPal, GFX_TAG_SHINY_INDICATOR};

static const struct SpriteTemplate sShinyIndicatorSpriteTemplate =
{
	.tileTag = GFX_TAG_SHINY_INDICATOR,
	.paletteTag = GFX_TAG_SHINY_INDICATOR,
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_ShinyIndicator,
};

static const struct SpriteTemplate sMegaIndicatorSpriteTemplate =
{
	.tileTag = GFX_TAG_MEGA_INDICATOR,
	.paletteTag = GFX_TAG_MEGA_INDICATOR,
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaIndicator,
};

static const struct SpriteTemplate sAlphaIndicatorSpriteTemplate =
{
	.tileTag = GFX_TAG_ALPHA_INDICATOR,
	.paletteTag = GFX_TAG_MEGA_INDICATOR,
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaIndicator,
};

static const struct SpriteTemplate sOmegaIndicatorSpriteTemplate =
{
	.tileTag = GFX_TAG_OMEGA_INDICATOR,
	.paletteTag = GFX_TAG_MEGA_INDICATOR,
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaIndicator,
};

static const struct SpriteTemplate sUltraIndicatorSpriteTemplate =
{
	.tileTag = GFX_TAG_ULTRA_INDICATOR,
	.paletteTag = GFX_TAG_MEGA_INDICATOR,
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaIndicator,
};

static const struct SpriteTemplate sMegaTriggerSpriteTemplate =
{
	.tileTag = GFX_TAG_MEGA_TRIGGER,
	.paletteTag = GFX_TAG_MEGA_TRIGGER,
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaTrigger,
};

static const struct SpriteTemplate sUltraTriggerSpriteTemplate =
{
	.tileTag = GFX_TAG_ULTRA_TRIGGER,
	.paletteTag = GFX_TAG_ULTRA_TRIGGER,
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaTrigger,
};

static const struct SpriteTemplate sZTriggerSpriteTemplate =
{
	.tileTag = GFX_TAG_Z_TRIGGER,
	.paletteTag = GFX_TAG_Z_TRIGGER,
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_ZTrigger,
};

static const struct SpriteTemplate sDynamaxIndicatorSpriteTemplate =
{
	.tileTag = GFX_TAG_DYNAMAX_INDICATOR,
	.paletteTag = GFX_TAG_MEGA_INDICATOR,
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_MegaIndicator,
};

static const struct SpriteTemplate sDynamaxTriggerSpriteTemplate =
{
	.tileTag = GFX_TAG_DYNAMAX_TRIGGER,
	.paletteTag = GFX_TAG_DYNAMAX_TRIGGER,
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_DynamaxTrigger,
};

const struct SpriteTemplate gRaidShieldSpriteTemplate =
{
	.tileTag = GFX_TAG_RAID_SHIELD,
	.paletteTag = TAG_HEALTHBAR_PLAYER1_TILE,
	.oam = &sRaidShieldOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = sSpriteAffineAnimTable_RaidShield,
	.callback = SpriteCB_RaidShield,
};

static const struct SpriteTemplate sLastBallTriggerSpriteTemplate =
{
	.tileTag = GFX_TAG_LAST_BALL_TRIGGER,
	.paletteTag = TAG_HEALTHBOX_PAL,
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_LastBallTrigger,
};

static const struct SpriteTemplate sTeamPreviewTriggerSpriteTemplate =
{
	.tileTag = GFX_TAG_TEAM_PREVIEW_TRIGGER,
	.paletteTag = TAG_HEALTHBOX_PAL,
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_TeamPreviewTrigger,
};

/*static const struct SpriteTemplate sFaintedMonIconTemplate =
{
	.tileTag = GFX_TAG_FAINTED_TEAM_PREVIEW_ICON,
	.paletteTag = POKE_ICON_BASE_PAL_TAG, //Used same palette as mon icon 0
	.oam = &sTriggerOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCallbackDummy,
};*/

static const struct SpriteTemplate sStatusIconTemplate =
{
	.tileTag = GFX_TAG_TEAM_PREVIEW_STATUS_ICON,
	.paletteTag = POKE_ICON_BASE_PAL_TAG, //Used same palette as mon icon 0
	.oam = &sIndicatorOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCallbackDummy,
};

static const struct OamData sTeamPreviewStatusBadgeOam =
{
	.affineMode = ST_OAM_AFFINE_OFF,
	.objMode = ST_OAM_OBJ_NORMAL,
	.shape = SPRITE_SHAPE(32x8),
	.size = SPRITE_SIZE(32x8),
	.priority = 0, //Above the textbox
};

static const struct SpriteTemplate sTeamPreviewStatusBadgeTemplate =
{
	.tileTag = GFX_TAG_TEAM_PREVIEW_STATUS_BADGE,
	.paletteTag = GFX_TAG_TEAM_PREVIEW_STATUS_BADGE,
	.oam = &sTeamPreviewStatusBadgeOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCallbackDummy,
};

static void SpriteCB_TeamPreviewCursor(struct Sprite* sprite);
static const struct SpriteTemplate sTeamPreviewCursorTemplate =
{
	.tileTag = GFX_TAG_TEAM_PREVIEW_CURSOR,
	.paletteTag = GFX_TAG_TEAM_PREVIEW_CURSOR,
	.oam = &sTriggerOam, //32x32
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_TeamPreviewCursor,
};

//Covers line 1 of the textbox past the name and level, over window 0: HP bar, the status symbol's sprite, then the type plates.
//BG0 tiles 0x110-0x18F are unused while choosing an action
static const struct WindowTemplate sTeamPreviewTypeWindowTemplate __attribute__((aligned(4))) =
{
	.bg = 0,
	.tilemapLeft = 13, //A 10 letter name + "Lv100" still fits to its left
	.tilemapTop = 15,
	.width = 16,
	.height = 2,
	.paletteNum = 6, //Menu elements palette, as the move menu's type window uses
	.baseBlock = 0x110,
};

static struct SpriteTemplate sTypeIconSpriteTemplate =
{
	.tileTag = 0xFFFF,
	.paletteTag = TYPE_ICON_TAG,
	.oam = &sTypeIconOAM,
	.anims = gDummySpriteAnimTable,
	.images = sTypeIconPicTable,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_CamomonsTypeIcon,
};

static struct SpriteTemplate sTypeIconSpriteTemplate2 =
{
	.tileTag = 0xFFFF,
	.paletteTag = TYPE_ICON_TAG_2,
	.oam = &sTypeIconOAM,
	.anims = gDummySpriteAnimTable,
	.images = sTypeIconPicTable,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_CamomonsTypeIcon,
};

//Declare the colours the trigger button doesn't light up
static const u16 sIgnoredTriggerColours[] =
{
	RGB(18, 14, 23), //Pink
	// RGB(16, 11, 23), //Purple
	// RGB(11, 4, 15), //Purple
	RGB(30, 23, 10), //Gold
	RGB(26, 18, 2), //Gold
	RGB(31, 31, 31), //White
	RGB(0, 0, 0), //Black
	RGB(4, 7, 0), //Dark Grey Circle Outline
	RGB(5, 5, 5), //Dark Grey Circle Outline
	RGB(7, 10, 8),
	RGB(7, 6, 6),
	RGB(15, 18, 16),
	RGB(10, 13, 12),
	RGB(13, 13, 11),
};

static bool8 IsIgnoredTriggerColour(u16 colour)
{
	for (u32 i = 0; i < ARRAY_COUNT(sIgnoredTriggerColours); ++i)
	{
		if (sIgnoredTriggerColours[i] == colour)
			return TRUE;
	}

	return FALSE;
}

static struct Sprite* GetHealthboxSprite(u8 bank)
{
	return &gSprites[gHealthboxSpriteIds[bank]];
}

static u16 ConvertColorToGrayscale(u16 colour)
{
	s32 r = colour & 31;
	s32 g = (colour >> 5) & 31;
	s32 b = (colour >> 10) & 31;
	s32 gray = (r * Q_8_8(0.3) + g * Q_8_8(0.59) + b * Q_8_8(0.1133)) >> 8;
	return RGB2(gray, gray, gray);
}

static u16 LightUpTriggerSymbol(u16 clra)
{
	u16 clrb = 0x7FFF;

	u32 currentAlpha  = 20;

	const u32 rbmask= ((0x1F)|(0x1F << 10)), gmask= 0x1F << 5;
	const u32 rbhalf= 0x4010, ghalf= 0x0200;

	// Red and blue
	u32 parta = clra & rbmask;
	u32 partb = clrb & rbmask;
	u32 part = (partb-parta) * (32 - ((currentAlpha < 0x100) ? currentAlpha : currentAlpha >> 12)) + parta*32 + rbhalf;
	u16 clr = (part >> 5) & rbmask;

	// Green
	parta = clra & gmask;
	partb = clrb & gmask;
	part = (partb-parta) * (32 - ((currentAlpha < 0x100) ? currentAlpha : currentAlpha >> 12)) + parta*32 + ghalf;
	clr |= (part >> 5) & gmask;

	return clr;
}

#define TRIGGER_BANK self->data[4]
#define PALETTE_STATE self->data[1]
#define TAG self->template->tileTag
#define PAL_TAG self->template->paletteTag

static void SpriteCB_MegaTrigger(struct Sprite* self)
{
	if (TAG == GFX_TAG_MEGA_TRIGGER)
	{
		if (!CanMegaEvolve(TRIGGER_BANK, FALSE) || gBattleSpritesDataPtr->bankData[TRIGGER_BANK].transformSpecies)
			self->invisible = TRUE;
		else
			self->invisible = FALSE;
	}
	else //Ultra Burst
	{
		if (!CanMegaEvolve(TRIGGER_BANK, TRUE) || gBattleSpritesDataPtr->bankData[TRIGGER_BANK].transformSpecies)
			self->invisible = TRUE;
		else
			self->invisible = FALSE;
	}

	s16 xShift = 0;
	if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
	{
		if (GetBattlerPosition(TRIGGER_BANK) == B_POSITION_PLAYER_LEFT)
			xShift = -48; //X Pos = 16
		else
			xShift = 10; //X Pos = 74
	}

	self->pos1.x = 64 + (32 / 2);
	self->pos1.y = 80 + (32 / 2);
	self->pos2.x = xShift;
	self->pos2.y = self->data[3];

	if (gBattlerControllerFuncs[TRIGGER_BANK] == (void*) (0x0802EA10 | 1) //Old HandleInputChooseMove
	||  gBattlerControllerFuncs[TRIGGER_BANK] == HandleInputChooseMove
	|| gBattlerControllerFuncs[TRIGGER_BANK] == HandleMoveSwitching)
	{
		if (self->data[3] > 0)
			self->data[3] -= 2;
		else
			self->data[3] = 0;
	}

	//Mega Trigger should recede and destroy itself as long as the game isn't
	//running one of the two mentioned functions.
	else if (gBattlerControllerFuncs[TRIGGER_BANK] != (void*) (0x08032C90 | 1)  //PlayerHandleChooseMove
		  && gBattlerControllerFuncs[TRIGGER_BANK] != (void*) (0x08032C4C | 1)) //HandleChooseMoveAfterDma3
	{
		if (self->data[3] < 32)
			self->data[3] += 2;
		else
		{
			DestroyMegaTriggers(self);
			return;
		}
	}

	const struct Evolution* evo;
	struct ChooseMoveStruct* moveInfo = (struct ChooseMoveStruct*) (&gBattleBufferA[TRIGGER_BANK][4]);
	if (TAG == GFX_TAG_MEGA_TRIGGER)
	{
		evo = CanMegaEvolve(TRIGGER_BANK, FALSE);
		if (evo->unknown != MEGA_VARIANT_ULTRA_BURST)
		{
			if (!moveInfo->canMegaEvolve)
				PALETTE_STATE = MegaTriggerGrayscale;
			else
			{
				if (gNewBS->megaData.chosen[TRIGGER_BANK])
					PALETTE_STATE = MegaTriggerLightUp;
				else
					PALETTE_STATE = MegaTriggerNormalColour;
			}
		}
	}
	else //TAG == GFX_TAG_ULTRA_TRIGGER
	{
		evo = CanMegaEvolve(TRIGGER_BANK, TRUE);
		if (evo->unknown == MEGA_VARIANT_ULTRA_BURST)
		{
			if (!moveInfo->canMegaEvolve)
				PALETTE_STATE = MegaTriggerGrayscale;
			else
			{
				if (gNewBS->ultraData.chosen[TRIGGER_BANK])
					PALETTE_STATE = MegaTriggerLightUp;
				else
					PALETTE_STATE = MegaTriggerNormalColour;
			}
		}
	}

	// Only change the palette if the state has changed
	if (PALETTE_STATE != self->data[2])
	{
		const u16* romPal = (PAL_TAG == GFX_TAG_ULTRA_TRIGGER) ? Ultra_TriggerPal : Mega_TriggerPal;
		u16* pal = &gPlttBufferFaded2[IndexOfSpritePaletteTag(PAL_TAG) * 16];
		u8 i;

		for(i = 1; i < 16; i++)
		{
			if (IsIgnoredTriggerColour(romPal[i])) continue;

			switch(PALETTE_STATE) {
				case MegaTriggerLightUp:
					pal[i] = LightUpTriggerSymbol(romPal[i]);
					break;
				case MegaTriggerNormalColour:
					pal[i] = romPal[i];
					break;
				case MegaTriggerGrayscale:
					pal[i] = ConvertColorToGrayscale(romPal[i]);
					break;
			}
		}

		self->data[2] = PALETTE_STATE;
	}
}

#define INDICATOR_BANK self->data[0]

static void SpriteCB_MegaIndicator(struct Sprite* self)
{
	struct Sprite* healthbox = GetHealthboxSprite(INDICATOR_BANK);

	//Hide if the healthbox its attached to is hidden
	if (healthbox->invisible)
	{
		self->invisible = TRUE;
		return;
	}
	else
	{
		self->invisible = FALSE;
	}

	switch(TAG) {
		case GFX_TAG_ALPHA_INDICATOR:
			if (!IsBluePrimal(INDICATOR_BANK))
			{
				self->invisible = TRUE;
				return;
			}
			break;

		case GFX_TAG_OMEGA_INDICATOR:
			if (!IsRedPrimal(INDICATOR_BANK))
			{
				self->invisible = TRUE;
				return;
			}
			break;

		case GFX_TAG_ULTRA_INDICATOR:
			if (!IsUltraNecrozma(INDICATOR_BANK))
			{
				self->invisible = TRUE;
				return;
			}
			break;

		case GFX_TAG_DYNAMAX_INDICATOR:
			if (gNewBS == NULL)
				return;

			if (!HasDynamaxSymbol(INDICATOR_BANK))
			{
				self->invisible = TRUE;
				return;
			}
			break;

		default: //GFX_TAG_MEGA_INDICATOR
			if (gNewBS == NULL)
				return;

			if (!IsMega(INDICATOR_BANK))
			{
				self->invisible = TRUE;
				return;
			}
	}

	/*
		Battle Speed builds OAM only in a frame's last step, so healthbox->oam is stale during the
		earlier steps and the indicator trailed a sliding healthbox. Work the coordinates out the
		way UpdateOamCoords does instead.
	*/
	s16 oamX = healthbox->pos1.x + healthbox->pos2.x + healthbox->centerToCornerVecX;
	s16 oamY = healthbox->pos1.y + healthbox->pos2.y + healthbox->centerToCornerVecY;

	if (healthbox->coordOffsetEnabled)
	{
		oamX += gSpriteCoordOffsetX;
		oamY += gSpriteCoordOffsetY;
	}

	u8 y = oamY; //oam.y is 8 bits
	s8 x = oamX & 0x1FF; //oam.x is 9 bits

	// Mirror healthbox priority
	self->oam.priority = healthbox->oam.priority;

	if (y)
	{
		self->invisible = FALSE;

		// Figure out the X position for the indicator - it differs depending on
		// the battle type and the side the healthbox represents.
		s16 shift = 60; // Halfway point for OAM, adjusted for BW battle hud

		if (SIDE(INDICATOR_BANK) == B_SIDE_OPPONENT)
			shift += 18;
		else
			shift += 26;

		// Convert the level to a string to get how long it is
		u8 buf[10];
		u8 stringlen = ConvertIntToDecimalStringN(buf, GetBankPartyData(INDICATOR_BANK)->level, 0, 3) - buf;

		// The x position depends on the X origin of the healthbox as well as
		// the string length
		if (SIDE(INDICATOR_BANK) == B_SIDE_OPPONENT)
			self->pos1.x = x + shift - 5 * stringlen;
		else
			self->pos1.x = (u8) x + shift - 5 * stringlen;

		u8 pingid = gBattleSpritesDataPtr->healthBoxesData[INDICATOR_BANK].healthboxBounceSpriteId;
		struct Sprite* ping = &gSprites[pingid];

		bool8 sineActive = (gBattleSpritesDataPtr->healthBoxesData[INDICATOR_BANK].healthboxIsBouncing);

		struct Sprite* shaker = &gSprites[gShakerData[1]];
		u8 hbid = gHealthboxSpriteIds[INDICATOR_BANK];

		if (sineActive)
		{
			self->pos1.y = healthbox->pos1.y - 4;
			self->pos2.y = Sine(ping->data[0], ping->data[2]);
			return;
		}
		else if (shaker->data[1] == hbid && gShakerData[0])
		{
			self->pos2.y = (shaker->data[2] & 1) ? -1 : 1;
			return;
		}

		// Fix indicator position
		self->pos1.y = healthbox->pos1.y - 5;
		self->pos2.x = 0;
		self->pos2.y = 0;
	}
	else
		self->invisible = TRUE;
}

// Recomputed every frame instead of tracking switches/faints/reshows
static void SpriteCB_ShinyIndicator(struct Sprite* self)
{
	u8 healthboxId = gHealthboxSpriteIds[INDICATOR_BANK];
	self->invisible = TRUE;

	// Healthbox ids are stale until the healthboxes are (re)created
	if (healthboxId >= MAX_SPRITES || !gSprites[healthboxId].inUse)
		return;

	u8 healthbarId = gSprites[healthboxId].data[5];
	if (healthbarId >= MAX_SPRITES || !gSprites[healthbarId].inUse)
		return;

	struct Sprite* healthbox = &gSprites[healthboxId];
	struct Sprite* healthbar = &gSprites[healthbarId];

	if (healthbox->invisible || healthbar->invisible
	|| !IsMonShiny(GetIllusionPartyData(INDICATOR_BANK)))
		return;

	// Place the star to the right of the level text
	self->invisible = FALSE;
	self->pos1.x = healthbar->pos1.x + 51;
	self->pos1.y = healthbar->pos1.y - 3;
	self->pos2.x = healthbar->pos2.x;
	self->pos2.y = healthbar->pos2.y;
	self->oam.priority = healthbar->oam.priority;
}

static void SpriteCB_ZTrigger(struct Sprite* self)
{
	s16 xShift = 0;
	if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
	{
		if (GetBattlerPosition(TRIGGER_BANK) == B_POSITION_PLAYER_LEFT)
			xShift = -48; //X Pos = 16
		else
			xShift = 10; //X Pos = 74
	}

	self->pos1.x = 64 + (32 / 2);
	self->pos1.y = 80 + (32 / 2);
	self->pos2.x = xShift;
	self->pos2.y = self->data[3];

	if (gBattlerControllerFuncs[TRIGGER_BANK] == (void*) (0x0802EA10 | 1) //Old HandleInputChooseMove
	||  gBattlerControllerFuncs[TRIGGER_BANK] == HandleInputChooseMove
	|| gBattlerControllerFuncs[TRIGGER_BANK] == HandleMoveSwitching)
	{
		struct ChooseMoveStruct* moveInfo = (struct ChooseMoveStruct*) (&gBattleBufferA[TRIGGER_BANK][4]);

		if (moveInfo->possibleZMoves[gMoveSelectionCursor[TRIGGER_BANK]]) //Viewing move that can become Z-Move
		{
			if (self->data[3] > 0)
				self->data[3] -= 2;
			else
				self->data[3] = 0;
		}
		else
		{
			if (self->data[3] < 32)
				self->data[3] += 2;
			else
				self->data[3] = 32;
		}
	}

	//Z-Move Trigger should recede and destroy itself as long as the game isn't
	//running one of the two mentioned functions.
	else if (gBattlerControllerFuncs[TRIGGER_BANK] != (void*) (0x08032C90 | 1)  //PlayerHandleChooseMove
		  && gBattlerControllerFuncs[TRIGGER_BANK] != (void*) (0x08032C4C | 1)) //HandleChooseMoveAfterDma3
	{
		if (self->data[3] < 32)
			self->data[3] += 2;
		else
		{
			DestroyZTrigger(self);
			return;
		}
	}

	if (gNewBS->zMoveData.viewing)
		PALETTE_STATE = MegaTriggerLightUp;
	else
		PALETTE_STATE = MegaTriggerNormalColour;

	// Only change the palette if the state has changed
	if (PALETTE_STATE != self->data[2])
	{
		u16* pal = &gPlttBufferFaded2[IndexOfSpritePaletteTag(GFX_TAG_Z_TRIGGER) * 16];
		u8 i;

		for(i = 1; i < 16; i++)
		{
			if (IsIgnoredTriggerColour(Z_Move_TriggerPal[i])) continue;

			switch(PALETTE_STATE) {
				case MegaTriggerLightUp:
					pal[i] = LightUpTriggerSymbol(Z_Move_TriggerPal[i]);
					break;
				case MegaTriggerNormalColour:
					pal[i] = Z_Move_TriggerPal[i];
					break;
			}
		}

		self->data[2] = PALETTE_STATE;
	}
}

static void SpriteCB_DynamaxTrigger(struct Sprite* self)
{
	s16 xShift = 0;
	if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
	{
		if (GetBattlerPosition(TRIGGER_BANK) == B_POSITION_PLAYER_LEFT)
			xShift = -48; //X Pos = 16
		else
			xShift = 10; //X Pos = 74
	}

	self->pos1.x = 64 + (32 / 2);
	self->pos1.y = 80 + (32 / 2);
	self->pos2.x = xShift;
	self->pos2.y = self->data[3];

	if (gBattlerControllerFuncs[TRIGGER_BANK] == (void*) (0x0802EA10 | 1) //Old HandleInputChooseMove
	||  gBattlerControllerFuncs[TRIGGER_BANK] == HandleInputChooseMove
	|| gBattlerControllerFuncs[TRIGGER_BANK] == HandleMoveSwitching)
	{
		struct ChooseMoveStruct* moveInfo = (struct ChooseMoveStruct*) (&gBattleBufferA[TRIGGER_BANK][4]);
		if (!moveInfo->dynamaxed && !moveInfo->canMegaEvolve && moveInfo->possibleMaxMoves[gMoveSelectionCursor[TRIGGER_BANK]]) //Viewing move that can become Max Move
		{
			if (self->data[3] > 0)
				self->data[3] -= 2;
			else
				self->data[3] = 0;
		}
		else
		{
			if (self->data[3] < 32)
				self->data[3] += 2;
			else
				self->data[3] = 32;
		}
	}

	//Dynamax Trigger should recede and destroy itself as long as the game isn't
	//running one of the two mentioned functions.
	else if (gBattlerControllerFuncs[TRIGGER_BANK] != (void*) (0x08032C90 | 1)  //PlayerHandleChooseMove
		  && gBattlerControllerFuncs[TRIGGER_BANK] != (void*) (0x08032C4C | 1)) //HandleChooseMoveAfterDma3
	{
		if (self->data[3] < 32)
			self->data[3] += 2;
		else
		{
			DestroyDynamaxTrigger(self);
			return;
		}
	}

	if (gNewBS->dynamaxData.viewing)
		PALETTE_STATE = MegaTriggerLightUp;
	else
		PALETTE_STATE = MegaTriggerNormalColour;

	// Only change the palette if the state has changed
	if (PALETTE_STATE != self->data[2])
	{
		u16* pal = &gPlttBufferFaded2[IndexOfSpritePaletteTag(GFX_TAG_DYNAMAX_TRIGGER) * 16];
		u8 i;

		for(i = 1; i < 16; i++)
		{
			if (IsIgnoredTriggerColour(Dynamax_TriggerPal[i])) continue;

			switch(PALETTE_STATE) {
				case MegaTriggerLightUp:
					pal[i] = LightUpTriggerSymbol(Dynamax_TriggerPal[i]);
					break;
				case MegaTriggerNormalColour:
					pal[i] = Dynamax_TriggerPal[i];
					break;
			}
		}

		self->data[2] = PALETTE_STATE;
	}
}

static void SpriteCB_LastBallTrigger(struct Sprite* self)
{
	self->pos2.x = -self->data[3];

	if (gBattlerControllerFuncs[TRIGGER_BANK] == (void*) (0x802E438 | 1) //Old HandleInputChooseAction
	||  gBattlerControllerFuncs[TRIGGER_BANK] == HandleInputChooseAction)
	{
		if (!CantCatchPokemonRightNow())
		{
			//Recede
			if (self->data[3] > 0)
				self->data[3] -= 2;
			else
				self->data[3] = 0;
		}
		else
		{
			if (self->data[3] < 32)
				self->data[3] += 2;
			else
				self->data[3] = 32;
		}
	}
	else if (gBattlerControllerFuncs[TRIGGER_BANK] != HandleChooseActionAfterDma3) //Last Ball Trigger should recede and destroy itself otherwise
	{
		if (self->data[3] < 32)
			self->data[3] += 2;
		else
		{
			void (*destructionFunc)(struct Sprite*) = (void*) (((u16) self->data[6]) | (((u16) self->data[7]) << 16));
			destructionFunc(self);
			return;
		}
	}
}

static void SpriteCB_TeamPreviewTrigger(struct Sprite* self)
{
	self->pos2.x = -self->data[3];

	if (gBattlerControllerFuncs[TRIGGER_BANK] == (void*) (0x802E438 | 1) //Old HandleInputChooseAction
	||  gBattlerControllerFuncs[TRIGGER_BANK] == HandleInputChooseAction)
	{
		if (self->data[3] > 0)
			self->data[3] -= 2; //Pop Out
		else
			self->data[3] = 0;
	}
	else if (gBattlerControllerFuncs[TRIGGER_BANK] != HandleChooseActionAfterDma3) //Team Preview Trigger should recede and destroy itself otherwise
	{
		if (self->data[3] < 32)
			self->data[3] += 2; //Recede
		else
		{
			void (*destructionFunc)(struct Sprite*) = (void*) (((u16) self->data[6]) | (((u16) self->data[7]) << 16));
			destructionFunc(self);
			return;
		}
	}
}

static void SpriteCB_RaidShield(struct Sprite* sprite)
{
	u8 bank = sprite->data[0];
	s16 offset = sprite->data[1];

	//Deal with bouncing player healthbox
	struct Sprite* healthbox = &gSprites[gHealthboxSpriteIds[bank]];
	sprite->pos1.x = healthbox->pos1.x + 50;
	sprite->pos1.y = healthbox->pos1.y + 12;

	sprite->pos2.x = offset;
	sprite->pos2.y = healthbox->pos2.y;
	sprite->subpriority = healthbox->subpriority;

	if (!healthbox->invisible)
		sprite->invisible = FALSE;
	else
		sprite->invisible = TRUE;
	
	if (sprite->affineAnimEnded && sprite->oam.affineMode == ST_OAM_AFFINE_DOUBLE)
	{
		//Remove the OAM matrix to save space in memory
		FreeSpriteOamMatrix(sprite);
		CalcCenterToCornerVec(sprite, sprite->oam.shape, sprite->oam.size, sprite->oam.affineMode);
	}
}

static bool8 ShouldHideTypeIconSprite(u8 bank)
{
	return gBattlerControllerFuncs[bank] != (void*) (0x08032C90 | 1) //PlayerHandleChooseMove
		&& gBattlerControllerFuncs[bank] != (void*) (0x0802EA10 | 1) //HandleInputChooseMove
		&& gBattlerControllerFuncs[bank] != (void*) (0x08032C4C | 1) //HandleChooseMoveAfterDma3
		&& gBattlerControllerFuncs[bank] != HandleInputChooseMove
		&& gBattlerControllerFuncs[bank] != HandleInputChooseTarget
		&& gBattlerControllerFuncs[bank] != HandleMoveSwitching
		&& gBattlerControllerFuncs[bank] != HandleInputChooseMove;
}

static void SpriteCB_CamomonsTypeIcon(struct Sprite* sprite)
{
	u8 position = sprite->data[0];
	u8 bank = sprite->data[1];

	if (sprite->data[2] == 10)
	{
		DestroyTypeIcon(sprite);
		return;
	}

	//Type icons should prepare to destroy themselves if the Player is not choosing an action
	if (ShouldHideTypeIconSprite(bank))
	{
		if (IS_SINGLE_BATTLE)
		{
			sprite->pos1.y += 1;
		}
		else //Double Battle
		{
			switch (position) {
				case B_POSITION_PLAYER_LEFT:
				case B_POSITION_PLAYER_RIGHT:
					sprite->pos1.x += 1;
					break;
				case B_POSITION_OPPONENT_LEFT:
				case B_POSITION_OPPONENT_RIGHT:
					sprite->pos1.x -= 1;
					break;
			}
		}

		++sprite->data[2];
		return;
	}

	bool8 posToCheck = IS_SINGLE_BATTLE ? TRUE : FALSE;
	if (IS_SINGLE_BATTLE)
	{
		if (sprite->pos1.y > sTypeIconPositions[position][posToCheck].y - 10)
			sprite-> pos1.y -= 1;
	}
	else //Double Battle
	{
		switch (position) {
			case B_POSITION_PLAYER_LEFT:
			case B_POSITION_PLAYER_RIGHT:
				if (sprite->pos1.x > sTypeIconPositions[position][posToCheck].x - 10)
					sprite->pos1.x -= 1;
				break;
			case B_POSITION_OPPONENT_LEFT:
			case B_POSITION_OPPONENT_RIGHT:
				if (sprite->pos1.x < sTypeIconPositions[position][posToCheck].x + 10)
					sprite->pos1.x += 1;
				break;
		}
	}

	//Deal with bouncing player healthbox, after it has finished animating
	if (IS_SINGLE_BATTLE && sprite->pos1.y <= sTypeIconPositions[position][posToCheck].y - 10)
	{
		struct Sprite* healthbox = &gSprites[gHealthboxSpriteIds[GetBattlerAtPosition(position)]];
		sprite->pos1.y += healthbox->pos2.y;
	}
	else if (!IS_SINGLE_BATTLE && sprite->pos1.x <= sTypeIconPositions[position][posToCheck].x - 10) // Double Battle
	{
		s16 originalY = sprite->data[3];
		struct Sprite* healthbox = &gSprites[gHealthboxSpriteIds[GetBattlerAtPosition(position)]];
		sprite->pos1.y = originalY + healthbox->pos2.y;
	}
}

void LoadRaidShieldGfx(void)
{
	if (IndexOfSpriteTileTag(GFX_TAG_RAID_SHIELD) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sRaidShieldSpriteSheet);
}

static bool8 ShinyIndicatorExists(u8 bank)
{
	for (u32 i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].callback == SpriteCB_ShinyIndicator && gSprites[i].data[0] == bank)
			return TRUE;
	}

	return FALSE;
}

static void TryCreateShinyIndicators(void)
{
	for (u32 bank = 0; bank < gBattlersCount; ++bank)
	{
		if (SIDE(bank) != B_SIDE_OPPONENT || ShinyIndicatorExists(bank))
			continue;

		if (IndexOfSpriteTileTag(GFX_TAG_SHINY_INDICATOR) == 0xFF)
			LoadSpriteSheet(&sShinyIndicatorSpriteSheet);
		LoadSpritePalette(&sShinyIndicatorPalette);

		u8 spriteId = CreateSprite(&sShinyIndicatorSpriteTemplate, 0, 0, 0);
		if (spriteId < MAX_SPRITES)
		{
			gSprites[spriteId].data[0] = bank;
			gSprites[spriteId].invisible = TRUE;
		}
	}
}

void LoadMegaGraphics(u8 state)
{
	u8 spriteId;

	if (state == 2) // Also runs when leaving the bag/party screens
		TryCreateShinyIndicators();

	if (state == 2 || state == 0xFF)
	{
		unusedArg bool8 loadedMegaGfx = IndexOfSpriteTileTag(GFX_TAG_MEGA_INDICATOR) != 0xFF;
		unusedArg bool8 loadedAlphaGfx = IndexOfSpriteTileTag(GFX_TAG_ALPHA_INDICATOR) != 0xFF;
		unusedArg bool8 loadedOmegaGfx = IndexOfSpriteTileTag(GFX_TAG_OMEGA_INDICATOR) != 0xFF;
		unusedArg bool8 loadedUltraGfx = IndexOfSpriteTileTag(GFX_TAG_ULTRA_INDICATOR) != 0xFF;;
		unusedArg bool8 loadedDynamaxGfx = IndexOfSpriteTileTag(GFX_TAG_DYNAMAX_INDICATOR) != 0xFF;

		#if (defined MEGA_EVOLUTION_FEATURE || defined DYNAMAX_FEATURE)
		LoadSpritePalette(&sMegaIndicatorPalette);
		#endif

		// Create a Mega Indicator for every bank
		for (u8 bank = 0; bank < gBattlersCount; ++bank)
		{
			if (state == 0xFF)
				bank = gActiveBattler;

			#ifdef MEGA_EVOLUTION_FEATURE
			if (IsMega(bank))
			{
				if (!loadedMegaGfx)
				{
					LoadCompressedSpriteSheetUsingHeap(&sMegaIndicatorSpriteSheet);
					loadedMegaGfx = TRUE;
				}

				spriteId = CreateSprite(&sMegaIndicatorSpriteTemplate, -10, 0, 1);
				gSprites[spriteId].data[0] = bank;
				gNewBS->megaIndicatorObjIds[bank] = spriteId + 1;
			}
			else if (IsBluePrimal(bank))
			{
				if (!loadedAlphaGfx)
				{
					LoadCompressedSpriteSheetUsingHeap(&sAlphaIndicatorSpriteSheet);
					loadedAlphaGfx = TRUE;
				}

				spriteId = CreateSprite(&sAlphaIndicatorSpriteTemplate, -10, 0, 1);
				gSprites[spriteId].data[0] = bank;
				gNewBS->megaIndicatorObjIds[bank] = spriteId + 1;
			}
			else if (IsRedPrimal(bank))
			{
				if (!loadedOmegaGfx)
				{
					LoadCompressedSpriteSheetUsingHeap(&sOmegaIndicatorSpriteSheet);
					loadedOmegaGfx = TRUE;
				}

				spriteId = CreateSprite(&sOmegaIndicatorSpriteTemplate, -10, 0, 1);
				gSprites[spriteId].data[0] = bank;
				gNewBS->megaIndicatorObjIds[bank] = spriteId + 1;
			}
			else if (IsUltraNecrozma(bank))
			{
				if (!loadedUltraGfx)
				{
					LoadCompressedSpriteSheetUsingHeap(&sUltraIndicatorSpriteSheet);
					loadedUltraGfx = TRUE;
				}

				spriteId = CreateSprite(&sUltraIndicatorSpriteTemplate, -10, 0, 1);
				gSprites[spriteId].data[0] = bank;
				gNewBS->megaIndicatorObjIds[bank] = spriteId + 1;
			}
			else
			#endif
				if (HasDynamaxSymbol(bank))
			{
				if (!loadedDynamaxGfx)
				{
					LoadCompressedSpriteSheetUsingHeap(&sDynamaxIndicatorSpriteSheet);
					loadedDynamaxGfx = TRUE;
				}

				spriteId = CreateSprite(&sDynamaxIndicatorSpriteTemplate, -10, 0, 1);
				gSprites[spriteId].data[0] = bank;
				gNewBS->megaIndicatorObjIds[bank] = spriteId + 1;
			}
			else
				gNewBS->megaIndicatorObjIds[bank] = 0;

			if (HasRaidShields(bank))
				CreateRaidShieldSprites();

			if (state == 0xFF)
				break; //Only need one iteration
		}
	}
}

void CreateMegaIndicatorAfterAnim(void)
{
	if (!gNewBS->megaIndicatorObjIds[gActiveBattler] && gActiveBattler < gBattlersCount)
	{
		LoadMegaGraphics(0xFF);
	}
}

//The Mega Graphics are usually loaded before, but this is placed here just in
//case the battle started against a Primal/Dynamax and their symbol wasn't loaded.
void TryLoadIndicatorForEachBank(void)
{
	for (gActiveBattler = 0; gActiveBattler < gBattlersCount; ++gActiveBattler)
		CreateMegaIndicatorAfterAnim();
}

void DestroyMegaIndicator(u8 bank)
{
	if (gNewBS->megaIndicatorObjIds[bank] > 0)
	{
		DestroySprite(&gSprites[gNewBS->megaIndicatorObjIds[bank] - 1]);
		gNewBS->megaIndicatorObjIds[bank] = 0;
	}
}

void TryLoadMegaTriggers(void)
{
	u8 spriteId, i;
	bool8 noNewMegaTrigger = FALSE;
	bool8 noNewUltraTrigger = FALSE;

	if (gBattleTypeFlags & (BATTLE_TYPE_SAFARI | BATTLE_TYPE_POKE_DUDE | BATTLE_TYPE_OLD_MAN))
		return;

	if (IndexOfSpritePaletteTag(GFX_TAG_MEGA_TRIGGER) == 0xFF)
		LoadSpritePalette(&sMegaTriggerPalette);
	if (IndexOfSpritePaletteTag(GFX_TAG_ULTRA_TRIGGER) == 0xFF)
		LoadSpritePalette(&sUltraTriggerPalette);
	if (IndexOfSpriteTileTag(GFX_TAG_MEGA_TRIGGER) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sMegaTriggerSpriteSheet);
	if (IndexOfSpriteTileTag(GFX_TAG_ULTRA_TRIGGER) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sUltraTriggerSpriteSheet);

	//See if there are old triggers that haven't disappeared yet
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (!gSprites[i].inUse)
			continue;

		if (gSprites[i].template->tileTag == GFX_TAG_MEGA_TRIGGER
		&& gSprites[i].data[4] == gActiveBattler)
			noNewMegaTrigger = TRUE;
		
		if (gSprites[i].template->tileTag == GFX_TAG_ULTRA_TRIGGER
		&& gSprites[i].data[4] == gActiveBattler)
			noNewUltraTrigger = TRUE;
	}

	if (!noNewMegaTrigger) //No old Mega Trigger exists
	{
		spriteId = CreateSprite(&sMegaTriggerSpriteTemplate, 130, 90, 1);
		gSprites[spriteId].data[3] = 32;
		gSprites[spriteId].pos1.y = -32;
		gSprites[spriteId].data[4] = gActiveBattler;
	}

	if (!noNewUltraTrigger) //No old Ultra Trigger exists
	{
		spriteId = CreateSprite(&sUltraTriggerSpriteTemplate, 130, 90, 1);
		gSprites[spriteId].data[3] = 32;
		gSprites[spriteId].pos1.y = -32;
		gSprites[spriteId].data[4] = gActiveBattler;
	}
}

static void DestroyMegaTriggers(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (!gSprites[i].inUse)
			continue;
	
		if (gSprites[i].template->tileTag == GFX_TAG_MEGA_TRIGGER
		||  gSprites[i].template->tileTag == GFX_TAG_ULTRA_TRIGGER)
			return; //Tiles and palette are still in use
	}

	FreeSpritePaletteByTag(GFX_TAG_MEGA_TRIGGER);
	FreeSpriteTilesByTag(GFX_TAG_MEGA_TRIGGER);
	FreeSpritePaletteByTag(GFX_TAG_ULTRA_TRIGGER);
	FreeSpriteTilesByTag(GFX_TAG_ULTRA_TRIGGER);
}

void TryLoadZTrigger(void)
{
	u8 spriteId, i;

	if (gBattleTypeFlags & (BATTLE_TYPE_SAFARI | BATTLE_TYPE_POKE_DUDE | BATTLE_TYPE_OLD_MAN))
		return;

	if (IndexOfSpritePaletteTag(GFX_TAG_Z_TRIGGER) == 0xFF)
		LoadSpritePalette(&sZTriggerPalette);
	if (IndexOfSpriteTileTag(GFX_TAG_Z_TRIGGER) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sZTriggerSpriteSheet);

	//See if there's an old trigger that hasn't disappeared yet
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse
		&& gSprites[i].template->tileTag == GFX_TAG_Z_TRIGGER
		&& gSprites[i].data[4] == gActiveBattler)
			return; //Don't create a new trigger
	}

	spriteId = CreateSprite(&sZTriggerSpriteTemplate, 130, 90, 1);
	gSprites[spriteId].data[3] = 32;
	gSprites[spriteId].pos1.y = -32;
	gSprites[spriteId].data[4] = gActiveBattler;
}

static void DestroyZTrigger(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].template->tileTag == GFX_TAG_Z_TRIGGER)
			return; //Tiles and palette are still in use
	}

	FreeSpritePaletteByTag(GFX_TAG_Z_TRIGGER);
	FreeSpriteTilesByTag(GFX_TAG_Z_TRIGGER);
}

void TryLoadDynamaxTrigger(void)
{
	u8 spriteId, i;

	if (gBattleTypeFlags & (BATTLE_TYPE_SAFARI | BATTLE_TYPE_POKE_DUDE | BATTLE_TYPE_OLD_MAN))
		return;

	if (!(gBattleTypeFlags & BATTLE_TYPE_DYNAMAX))
		return;

	if (IndexOfSpritePaletteTag(GFX_TAG_DYNAMAX_TRIGGER) == 0xFF)
		LoadSpritePalette(&sDynamaxTriggerPalette);
	if (IndexOfSpriteTileTag(GFX_TAG_DYNAMAX_TRIGGER) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sDynamaxTriggerSpriteSheet);

	//See if there's an old trigger that hasn't disappeared yet
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse
		&& gSprites[i].template->tileTag == GFX_TAG_DYNAMAX_TRIGGER
		&& gSprites[i].data[4] == gActiveBattler)
			return; //Don't create a new trigger
	}

	spriteId = CreateSprite(&sDynamaxTriggerSpriteTemplate, 130, 90, 1);
	gSprites[spriteId].data[3] = 32;
	gSprites[spriteId].pos1.y = -32;
	gSprites[spriteId].data[4] = gActiveBattler;
}

static void DestroyDynamaxTrigger(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].template->tileTag == GFX_TAG_DYNAMAX_TRIGGER)
			return; //Tiles and palette are still in use
	}

	FreeSpritePaletteByTag(GFX_TAG_DYNAMAX_TRIGGER);
	FreeSpriteTilesByTag(GFX_TAG_DYNAMAX_TRIGGER);
}

static void DestroyRaidShieldSpriteAndMatrix(struct Sprite *sprite)
{
	m4aMPlayStop(&gMPlayInfo_SE1);
	m4aMPlayStop(&gMPlayInfo_SE2);
	PlaySE(0xBF); //Screen break

	FreeSpriteOamMatrix(sprite);
	DestroySprite(sprite);
}

void DestroyRaidShieldSprite(void)
{
	u8 i;
	++gNewBS->dynamaxData.shieldsDestroyed;

	for (i = 0; i < MAX_NUM_RAID_SHIELDS; ++i)
	{
		if (gNewBS->dynamaxData.shieldSpriteIds[i] == 0)
			break; //No more sprites

		if (gNewBS->dynamaxData.shieldCount - i - gNewBS->dynamaxData.shieldsDestroyed <= 0)
		{
			struct Sprite* sprite = &gSprites[gNewBS->dynamaxData.shieldSpriteIds[i] - 1];
			gNewBS->dynamaxData.shieldSpriteIds[i] = 0;

			//Turn on affine anims again since they were turned off earlier
			sprite->oam.affineMode = ST_OAM_AFFINE_DOUBLE;
			CalcCenterToCornerVec(sprite, sprite->oam.shape, sprite->oam.size, sprite->oam.affineMode);
			InitSpriteAffineAnim(sprite);
			StartSpriteAffineAnim(sprite, 1);
			StoreSpriteCallbackInData6(sprite, DestroyRaidShieldSpriteAndMatrix);
			sprite->callback = RunStoredCallbackWhenAffineAnimEnds;
		}
	}
}

void TryLoadTypeIcons(void)
{
	if (
	#ifndef HEALTHBAR_TYPE_ICONS
	((gBattleTypeFlags & BATTLE_TYPE_CAMOMONS)
	 #ifdef FLAG_HEALTHBAR_TYPE_ICONS
	 || FlagGet(FLAG_HEALTHBAR_TYPE_ICONS)
	 #endif
	) &&
	#endif
	!(gBattleTypeFlags & BATTLE_TYPE_LINK))
	{
		if (IndexOfSpritePaletteTag(TYPE_ICON_TAG) == 0xFF)
		{
			LoadSpritePalette(&sTypeIconPalTemplate);
			LoadSpritePalette(&sTypeIconPalTemplate2);
		}

		for (u8 position = 0; position < gBattlersCount; ++position)
		{
			u8 bank = GetBattlerAtPosition(position);

			if (!BATTLER_ALIVE(GetBattlerAtPosition(position)))
				continue;

			u8 type1, type2;
			struct Pokemon* monIllusion = GetIllusionPartyData(bank);
			if (monIllusion != GetBankPartyData(bank)) //Under Illusion
			{
				type1 = GetMonType(monIllusion, 0);
				type2 = GetMonType(monIllusion, 1);
			}
			else
			{
				type1 = gBattleMons[bank].type1;
				type2 = gBattleMons[bank].type2;
			}

			u8 totalTypes = type1 == type2 ? 1 : 2; // Skip drawing the same type twice, but ensure monotype icon is drawn in type #2's position to look nice
			u8 startingTypeNum = 0; // Start drawing from first slot by default (dual types & monotype in double battles)
			
			// If the Pokemon is a monotype in a single battle, overwrite the counts to instead draw from the second slot so it aligns nicely with the battle hud
			if (IS_SINGLE_BATTLE && totalTypes == 1)
			{
				startingTypeNum = 1;
				totalTypes = 2;
			}

			for (u8 typeNum = startingTypeNum; typeNum < totalTypes; ++typeNum) //Load each type
			{
				u8 spriteId;
				s16 x, y;
				if (IS_SINGLE_BATTLE)
				{
					x = sTypeIconPositions[position][IS_SINGLE_BATTLE].x + (9 * typeNum); //Calculate pos for second type icon
					y = sTypeIconPositions[position][IS_SINGLE_BATTLE].y;
				}
				else // Double Battle
				{
					x = sTypeIconPositions[position][IS_SINGLE_BATTLE].x;
					y = sTypeIconPositions[position][IS_SINGLE_BATTLE].y + (11 * typeNum); //2nd type is 13px below
				}

				u8 type = (typeNum == 0) ? type1 : type2;

				switch (type) { //Certain types have a different palette
					case TYPE_NORMAL:
					case TYPE_FLYING:
					case TYPE_POISON:
					case TYPE_GROUND:
					case TYPE_DRAGON:
					case TYPE_MYSTERY:
					case TYPE_ROOSTLESS:
					case TYPE_BLANK:
						spriteId = CreateSpriteAtEnd(&sTypeIconSpriteTemplate2, x, y, 0xFF);
						break;
					default:
						spriteId = CreateSpriteAtEnd(&sTypeIconSpriteTemplate, x, y, 0xFF);
				}

				if (spriteId != MAX_SPRITES)
				{
					struct Sprite* sprite = &gSprites[spriteId];
					sprite->data[0] = position;
					sprite->data[1] = gActiveBattler;
					sprite->data[3] = y; //Save original y-value for bouncing
					RequestSpriteFrameImageCopy(type, sprite->oam.tileNum, sprite->images);
				}
			}
		}
	}
}

void DestroyTypeIcon(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	//Check if any more type icons are still on the screen
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].template->paletteTag == TYPE_ICON_TAG)
			return;
	}

	//Free palette if no type icons are left
	FreeSpritePaletteByTag(TYPE_ICON_TAG);
	FreeSpritePaletteByTag(TYPE_ICON_TAG_2);
}

// gLastUsedBall lives in unsaved RAM, so it's mirrored to a var that survives a reload
u16 GetPersistedLastUsedBall(void)
{
	if (gLastUsedBall != ITEM_NONE)
		return gLastUsedBall;

	return VarGet(VAR_LAST_USED_BALL);
}

void SetPersistedLastUsedBall(u16 ball)
{
	gLastUsedBall = ball;
	VarSet(VAR_LAST_USED_BALL, ball);
}

u16 GetLastUsedBall(void)
{
	u16 lastBall;

	if (!FlagGet(FLAG_OPTIONS_LAST_USED_BALL))
		return GetBestBallInBag();

	lastBall = GetPersistedLastUsedBall();
	if (lastBall != ITEM_NONE
	&& GetPocketByItemId(lastBall) == POCKET_POKEBALLS
	&& CheckBagHasItem(lastBall, 1))
		return lastBall;

	return ITEM_POKE_BALL; //Never threw one, or ran out of it
}

bool8 CantLoadLastBallTrigger(void)
{
	u16 lastUsedBall = GetLastUsedBall();

	return (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
		|| CantCatchPokemonRightNow()
		// || (!gNewBS->threwBall //Haven't thrown a ball
		//  #ifdef FLAG_ALWAYS_SHOW_LAST_BALL
		//  && !FlagGet(FLAG_ALWAYS_SHOW_LAST_BALL) //And the ball shouldn't show until the player has
		//  #endif
		// )
		|| GetPocketByItemId(lastUsedBall) != POCKET_POKEBALLS
		|| !CheckBagHasItem(lastUsedBall, 1);
}

void TryLoadLastUsedBallTrigger(void)
{
	u8 spriteId, i;

	if (CantLoadLastBallTrigger())
		return;

	//if (IndexOfSpritePaletteTag(GFX_TAG_LAST_BALL_TRIGGER) == 0xFF)
	//	LoadSpritePalette(&sLastBallTriggerPalette);
	if (IndexOfSpriteTileTag(GFX_TAG_LAST_BALL_TRIGGER) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sLastBallTriggerSpriteSheet);

	//See if there's an old trigger that hasn't disappeared yet
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse
		&& gSprites[i].template->tileTag == GFX_TAG_LAST_BALL_TRIGGER)
			return; //Don't create a new trigger
	}

	spriteId = CreateSprite(&sLastBallTriggerSpriteTemplate, 0 + (32 / 2), 72 + (32 / 2), 1);
	if (spriteId < MAX_SPRITES)
	{
		gSprites[spriteId].data[3] = 32;
		gSprites[spriteId].data[4] = gActiveBattler;
		gSprites[spriteId].data[6] = ((u32) DestroyLastBallTrigger) & 0xFFFF;
		gSprites[spriteId].data[7] = ((u32) DestroyLastBallTrigger) >> 16;
	}
	
	spriteId = AddItemIconSprite(GFX_TAG_LAST_BALL_TRIGGER_BALL, GFX_TAG_LAST_BALL_TRIGGER_BALL, GetLastUsedBall());
	if (spriteId < MAX_SPRITES)
	{
		gSprites[spriteId].pos1.x = -1 + (40 / 2);
		gSprites[spriteId].pos1.y = 75 + (40 / 2);
		gSprites[spriteId].data[3] = 32;
		gSprites[spriteId].data[4] = gActiveBattler;
		gSprites[spriteId].data[6] = ((u32) DestroyLastBallTriggerBall) & 0xFFFF;
		gSprites[spriteId].data[7] = ((u32) DestroyLastBallTriggerBall) >> 16;
		gSprites[spriteId].callback = SpriteCB_LastBallTrigger;
	}
}

static void DestroyLastBallTrigger(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].template->tileTag == GFX_TAG_LAST_BALL_TRIGGER)
			return; //Tiles and palette are still in use
	}

	//FreeSpritePaletteByTag(GFX_TAG_LAST_BALL_TRIGGER);
	FreeSpriteTilesByTag(GFX_TAG_LAST_BALL_TRIGGER);
}

static void DestroyLastBallTriggerBall(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].template->tileTag == GFX_TAG_LAST_BALL_TRIGGER_BALL)
			return; //Tiles and palette are still in use
	}

	FreeSpritePaletteByTag(GFX_TAG_LAST_BALL_TRIGGER_BALL);
	FreeSpriteTilesByTag(GFX_TAG_LAST_BALL_TRIGGER_BALL);
}

bool8 DidPlayerUseLastBallAndTryUpdateControllerFunc(void)
{
	if (gNewBS->usedLastBall)
	{
		gNewBS->usedLastBall = FALSE; //So bag can be opened normally again
		gBattlerControllerFuncs[gActiveBattler] = (void*) (0x803073C | 1); //CompleteWhenChoseItem
		return TRUE;
	}

	return FALSE;
}

bool8 CantLoadTeamPreviewTrigger(void)
{
	if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER)) //Wild Battle
		return TRUE; //No enemy team

	if (gBattleTypeFlags & BATTLE_TYPE_FRONTIER
	&& BATTLE_FACILITY_NUM == IN_BATTLE_OBSERVATORY)
		return TRUE; //No point in showing here

	if (gBattleTypeFlags & BATTLE_TYPE_LINK)
		return FALSE; //TODO: Not unless the player selects it beforehand

	#ifdef TEAM_PREVIEW_TRIGGER
	return FALSE;
	#else
	return (gBattleTypeFlags & BATTLE_TYPE_FRONTIER) == 0;
	#endif
}

void TryLoadTeamPreviewTrigger(void)
{
	u8 spriteId, i;

	if (CantLoadTeamPreviewTrigger())
		return;

	if (IndexOfSpriteTileTag(GFX_TAG_TEAM_PREVIEW_TRIGGER) == 0xFF)
		LoadCompressedSpriteSheetUsingHeap(&sTeamPreviewTriggerSpriteSheet);
	//if (IndexOfSpritePaletteTag(GFX_TAG_TEAM_PREVIEW_TRIGGER) == 0xFF)
	//	LoadSpritePalette(&sTeamPreviewTriggerPalette);

	//See if there's an old trigger that hasn't disappeared yet
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse
		&& gSprites[i].template->tileTag == GFX_TAG_TEAM_PREVIEW_TRIGGER)
			return; //Don't create a new trigger
	}

	spriteId = CreateSprite(&sTeamPreviewTriggerSpriteTemplate, 0 + (32 / 2), 72 + (32 / 2), 1);
	if (spriteId < MAX_SPRITES)
	{
		gSprites[spriteId].data[3] = 32;
		gSprites[spriteId].data[4] = gActiveBattler;
		gSprites[spriteId].data[6] = ((u32) DestroyTeamPreviewTrigger) & 0xFFFF;
		gSprites[spriteId].data[7] = ((u32) DestroyTeamPreviewTrigger) >> 16;
	}
}

static void DestroyTeamPreviewTrigger(struct Sprite* sprite)
{
	u32 i;
	DestroySprite(sprite);

	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse && gSprites[i].template->tileTag == GFX_TAG_TEAM_PREVIEW_TRIGGER)
			return; //Tiles and palette are still in use
	}

	//FreeSpritePaletteByTag(GFX_TAG_TEAM_PREVIEW_TRIGGER);
	FreeSpriteTilesByTag(GFX_TAG_TEAM_PREVIEW_TRIGGER);
}

static bool8 CanShowEnemyMonIcon(u8 monId)
{
	#ifdef DEBUG_QUICK_BATTLES
	return TRUE;
	#endif

	if (gBattleTypeFlags & BATTLE_TYPE_FRONTIER)
	{
		if (!IsRandomBattleTowerBattle()
		&& VarGet(VAR_BATTLE_FACILITY_POKE_NUM) >= PARTY_SIZE) //Normal 6v6 Battle
			return TRUE; //Gain access to team preview
	}
	else if (gBattleTypeFlags & BATTLE_TYPE_LINK)
		return TRUE; //Can always see link opponent's team
	#ifdef FLAG_SANDBOX_MODE
	else if (FlagGet(FLAG_SANDBOX_MODE)) //Doesn't help in Frontier
		return TRUE;
	#endif

	return (gNewBS->revealedEnemyMons & gBitTable[monId]) != 0;
}

static bool8 EntireEnemyTeamRevealed(void)
{
	u32 i;

	for (i = 0; i < PARTY_SIZE; ++i)
	{
		u16 species = GetMonData(&gEnemyParty[i], MON_DATA_SPECIES2, NULL);

		if (species != SPECIES_NONE && species != SPECIES_EGG)
		{
			if (!CanShowEnemyMonIcon(i))
				return FALSE;
		}
	}

	return TRUE;
}

// Tags 3-5 past the icon base are the extra icon palettes battles never load, so FreeMonIconPalettes() already frees these copies
#define FAINTED_MON_ICON_PAL_TAG(iconPalId) (POKE_ICON_BASE_PAL_TAG + 3 + (iconPalId))

static u8 LoadFaintedMonIconPalette(u16 species)
{
	u32 i;
	u16 darkPal[16];
	u8 iconPalId = GetMonIconPaletteIndexFromSpecies(species);
	u16 tag = FAINTED_MON_ICON_PAL_TAG(iconPalId);
	u8 palSlot = IndexOfSpritePaletteTag(tag);

	if (palSlot != 0xFF)
		return palSlot;

	const u16* srcPal = &gPlttBufferUnfaded2[IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + iconPalId) * 16];
	struct SpritePalette darkSpritePal = {darkPal, tag};

	for (i = 0; i < NELEMS(darkPal); ++i)
	{
		u16 colour = srcPal[i];
		darkPal[i] = RGB((colour & 0x1F) / 2, ((colour >> 5) & 0x1F) / 2, ((colour >> 10) & 0x1F) / 2);
	}

	return LoadSpritePalette(&darkSpritePal);
}

#define TEAM_PREVIEW_ICON_X(slot) ((64 + (32 / 2)) + (40 * ((slot) % 3))) //Icon centres
#define TEAM_PREVIEW_ICON_Y(slot) ((20 + (32 / 2)) + (40 * ((slot) / 3)))
#define TEAM_PREVIEW_CURSOR_TIP_X 25 //The arrow's point within its 32x32 frame
#define TEAM_PREVIEW_FONT 2
#define TEAM_PREVIEW_LINE_1_Y 2
#define TEAM_PREVIEW_LINE_2_Y 18
#define TEAM_PREVIEW_TEXTBOX_SCREEN_X 8 //Window 0's top-left corner on screen
#define TEAM_PREVIEW_TEXTBOX_SCREEN_Y 120
#define STATUS_BADGE_ART_X 11 //The symbol sits this far into its 32x8 frame
#define TYPE_PLATE_WIDTH 32
#define TYPE_PLATE_BG_COLOUR 14
#define TEXTBOX_BG_COLOUR 15

enum //Frame order of the party menu's status symbols
{
	STATUS_BADGE_PSN,
	STATUS_BADGE_PAR,
	STATUS_BADGE_SLP,
	STATUS_BADGE_FRZ,
	STATUS_BADGE_BRN,
	STATUS_BADGE_PKRS,
	STATUS_BADGE_FNT,
	STATUS_BADGE_NONE,
};

static const u8 sTeamPreviewTextColours[] = {TEXTBOX_BG_COLOUR, 1, 6}; //Same as the battle message box

#define TEAM_PREVIEW_SMALL_FONT 0
#define TEAM_PREVIEW_DETAILS_X 2
#define TEAM_PREVIEW_DETAILS_MAX_X (28 * 8 - 2) //Window 0's width
#define TEAM_PREVIEW_ITEM_TEXT_X (TEAM_PREVIEW_DETAILS_X + 8 + 2) //Past the 8x8 held item icon

//The type plates fill all 16 colours of palette 6, so the HP bar's tiles are switched to their own BG palette.
//Nothing else in battle uses BG palette 7 (textbox 0-1, terrain 2-4, windows 0/5/6, move anims 8-9).
//It is built from the battle healthbar's palette so the two bars match; 14 and 15 mirror palette 6's
//background and white so the label and empty space print the same in either palette
#define HP_BAR_BG_PALETTE 7
#define HP_BAR_OUTLINE 1
#define HP_BAR_GREEN 2 //Each fill colour's shade is the next index
#define HP_BAR_YELLOW 4
#define HP_BAR_RED 6
#define HP_BAR_EMPTY 8
#define HP_BAR_SHADE(colour) ((colour) + 1)
#define HP_LABEL_X 1 //Label and bar sit at a fixed spot in the type window so they don't shift as the type count changes
#define HP_LABEL_Y 1 //Font 0's glyphs start 4 rows down, so this centres the 7 px label on the bar
#define HP_BAR_Y 6 //Centred on the plates
//The status symbol sits between the HP bar and the plates. Two plates start at 64, three at 32.
//The left edge can't move: the name and level need everything left of the type window
#define STATUS_BADGE_ART_WIDTH 10
#define STATUS_BADGE_X (64 - 6 - STATUS_BADGE_ART_WIDTH) //Where the symbol's art starts in the type window
#define HP_BAR_END_X (STATUS_BADGE_X - 4) //One past the bar's outline
#define STATUS_BADGE_X_THREE_TYPES (32 - 2 - STATUS_BADGE_ART_WIDTH) //Three plates leave no room to spare
#define HP_BAR_END_X_THREE_TYPES (STATUS_BADGE_X_THREE_TYPES - 2) //And none for the label either
#define HP_BAR_HEIGHT 5 //Outline, shade, colour, shade, outline - same as the healthbox's
#define TEAM_PREVIEW_TYPE_WINDOW_WIDTH (16 * 8)

static const u8 sTeamPreviewTypeWindowTextColours[] = {TYPE_PLATE_BG_COLOUR, 15, TYPE_PLATE_BG_COLOUR}; //White and unshadowed, like the plates' labels

//Summary screen order, then the two it doesn't show
static const u8 sTeamPreviewStatOrder[] = {STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPEED, STAT_ACC, STAT_EVASION};
static const u8* const sTeamPreviewStatNames[] =
{
	gText_TeamPreviewStatAtk,
	gText_TeamPreviewStatDef,
	gText_TeamPreviewStatSpA,
	gText_TeamPreviewStatSpD,
	gText_TeamPreviewStatSpe,
	gText_TeamPreviewStatAcc,
	gText_TeamPreviewStatEva,
};
#define NUM_MAIN_STATS 5 //The ones "All" stands for: the first five above

static u8 GetActiveEnemyBattlerForPartySlot(u8 slot)
{
	u8 bank = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);

	if (gBattlerPartyIndexes[bank] == slot)
		return bank;

	if (IS_DOUBLE_BATTLE)
	{
		bank = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
		if (gBattlerPartyIndexes[bank] == slot)
			return bank;
	}

	return MAX_BATTLERS_COUNT;
}

//The Pokemon whose species, name and types the player is shown for this slot
static struct Pokemon* GetTeamPreviewDisplayMon(u8 slot)
{
	u8 bank;

	if (GetMonAbility(&gEnemyParty[slot]) == ABILITY_ILLUSION
	&& !EntireEnemyTeamRevealed() //A fully revealed team already gives the disguise away
	&& (bank = GetActiveEnemyBattlerForPartySlot(slot)) < MAX_BATTLERS_COUNT)
		return GetIllusionPartyData(bank);

	return &gEnemyParty[slot];
}

static bool8 HasTypePlate(u8 type)
{
	//The ids in between are Roost/blank markers or unused, and type + 1 would land on the "-TYPE-"/"-POWER-" labels
	return type <= TYPE_DARK || type == TYPE_FAIRY;
}

static u8 GetTeamPreviewTypes(u8 slot, struct Pokemon* displayMon, u8* types)
{
	u32 i, j;
	u8 count = 0;
	u8 rawTypes[3] = {TYPE_BLANK, TYPE_BLANK, TYPE_BLANK};
	u8 bank = GetActiveEnemyBattlerForPartySlot(slot);

	if (displayMon == &gEnemyParty[slot] && bank < MAX_BATTLERS_COUNT && BATTLER_ALIVE(bank))
	{
		rawTypes[0] = gBattleMons[bank].type1;
		rawTypes[1] = gBattleMons[bank].type2;
		rawTypes[2] = gBattleMons[bank].type3;
	}
	else //Benched, or disguised - Illusion shows the disguise's types, like the healthbar's type icons
	{
		rawTypes[0] = GetMonType(displayMon, 0);
		rawTypes[1] = GetMonType(displayMon, 1);
	}

	for (i = 0; i < NELEMS(rawTypes); ++i)
	{
		if (!HasTypePlate(rawTypes[i]))
			continue;

		for (j = 0; j < count && types[j] != rawTypes[i]; ++j);

		if (j == count)
			types[count++] = rawTypes[i];
	}

	if (count == 0)
		types[count++] = TYPE_MYSTERY;

	return count;
}

static void GetTeamPreviewHPAndStatus(u8 slot, u16* hp, u16* maxHP, u32* status)
{
	u8 bank = GetActiveEnemyBattlerForPartySlot(slot);

	if (bank < MAX_BATTLERS_COUNT && BATTLER_ALIVE(bank))
	{
		*hp = gBattleMons[bank].hp;
		*maxHP = gBattleMons[bank].maxHP;
		*status = gBattleMons[bank].status1;
	}
	else
	{
		*hp = GetMonData(&gEnemyParty[slot], MON_DATA_HP, NULL);
		*maxHP = GetMonData(&gEnemyParty[slot], MON_DATA_MAX_HP, NULL);
		*status = GetMonData(&gEnemyParty[slot], MON_DATA_STATUS, NULL);
	}
}

static bool8 IsEnemyItemRevealed(u8 slot)
{
	return (gNewBS->revealedEnemyItems & gBitTable[slot]) != 0;
}

static u16 GetTeamPreviewHeldItem(u8 slot)
{
	u8 bank = GetActiveEnemyBattlerForPartySlot(slot);

	if (bank < MAX_BATTLERS_COUNT && BATTLER_ALIVE(bank))
		return ITEM(bank);

	if (gNewBS->corrodedItems[B_SIDE_OPPONENT] & gBitTable[slot]) //Still in the party data, but gone for the rest of the battle
		return ITEM_NONE;

	return GetMonData(&gEnemyParty[slot], MON_DATA_HELD_ITEM, NULL);
}

static void LoadTeamPreviewHPBarPalette(void)
{
	const u16* healthbarPal = gHealthbarPals[1].data;
	u16 pal[16] = {0};

	pal[HP_BAR_OUTLINE] = healthbarPal[1];
	pal[HP_BAR_GREEN] = healthbarPal[10];
	pal[HP_BAR_SHADE(HP_BAR_GREEN)] = healthbarPal[11];
	pal[HP_BAR_YELLOW] = healthbarPal[12];
	pal[HP_BAR_SHADE(HP_BAR_YELLOW)] = healthbarPal[13];
	pal[HP_BAR_RED] = healthbarPal[14];
	pal[HP_BAR_SHADE(HP_BAR_RED)] = healthbarPal[15];
	pal[HP_BAR_EMPTY] = healthbarPal[2];
	pal[HP_BAR_SHADE(HP_BAR_EMPTY)] = healthbarPal[5];
	pal[TYPE_PLATE_BG_COLOUR] = gPlttBufferUnfaded[TEXTBOX_BG_COLOUR];
	pal[15] = gPlttBufferUnfaded[6 * 0x10 + 15]; //Palette 6's white, for the label

	LoadPalette(pal, HP_BAR_BG_PALETTE * 0x10, sizeof(pal));
}

//Run after PutWindowTilemap, which resets every cell to the window's palette
static void SwitchHPBarTilesPalette(u8 barEndX)
{
	u32 x, y;
	u16* tilemap = GetBgTilemapBuffer(sTeamPreviewTypeWindowTemplate.bg);

	for (y = 0; y < sTeamPreviewTypeWindowTemplate.height; ++y)
	{
		for (x = 0; x < (barEndX + 7) / 8U; ++x) //The bar's tiles never share pixels with a plate
		{
			u16* cell = &tilemap[(sTeamPreviewTypeWindowTemplate.tilemapTop + y) * 32 + sTeamPreviewTypeWindowTemplate.tilemapLeft + x];
			*cell = (*cell & 0x0FFF) | (HP_BAR_BG_PALETTE << 12);
		}
	}
}

static void FillHPBarRow(u8 windowId, u8 colour, s32 left, s32 right, u8 y)
{
	//A bare index, not PIXEL_FILL: FillBitmapRect4Bit ORs the whole byte into an even pixel's, so a doubled
	//nibble bleeds into the odd pixel beside it wherever a span ends on an even x
	if (right >= left)
		FillWindowPixelRect(windowId, colour, left, y, right - left + 1, 1);
}

static void DrawTeamPreviewHPBar(u8 windowId, u16 hp, u16 maxHP, u8 barEndX, bool8 showLabel)
{
	u32 row;
	s32 barLeft = HP_LABEL_X;
	s32 barRight = barEndX - 1;
	s32 fillRight = barLeft; //Nothing filled
	u8 colour = HP_BAR_GREEN;

	if (showLabel)
	{
		AddTextPrinterParameterized4(windowId, TEAM_PREVIEW_SMALL_FONT, HP_LABEL_X, HP_LABEL_Y, 0, 0, sTeamPreviewTypeWindowTextColours, 0, gText_TeamPreviewHp);
		barLeft += GetStringWidth(TEAM_PREVIEW_SMALL_FONT, gText_TeamPreviewHp, 0) + 2;
		fillRight = barLeft;
	}

	s32 innerWidth = barRight - barLeft - 1;

	if (hp > 0 && maxHP > 0)
	{
		fillRight = barLeft + (hp * innerWidth + maxHP - 1) / maxHP; //Round up so a sliver of HP still shows

		if (hp * 5 <= maxHP) //Same thresholds as the healthbar
			colour = HP_BAR_RED;
		else if (hp * 2 <= maxHP)
			colour = HP_BAR_YELLOW;
	}

	for (row = 0; row < HP_BAR_HEIGHT; ++row)
	{
		u8 y = HP_BAR_Y + row;
		bool8 middleRow = (row == HP_BAR_HEIGHT / 2);

		FillHPBarRow(windowId, HP_BAR_OUTLINE, barLeft, barRight, y);
		if (row == 0 || row == HP_BAR_HEIGHT - 1)
			continue;

		FillHPBarRow(windowId, middleRow ? HP_BAR_EMPTY : HP_BAR_SHADE(HP_BAR_EMPTY), barLeft + 1, barRight - 1, y);
		FillHPBarRow(windowId, middleRow ? colour : HP_BAR_SHADE(colour), barLeft + 1, min(barRight - 1, fillRight), y);
	}
}

#define TEAM_PREVIEW_DETAIL_GAP 4 //Between entries on line 2, a little under a space
#define TEAM_PREVIEW_WORD_GAP 2 //Between the words of one entry

static void PrintTeamPreviewDetail(const u8* text, u8 x)
{
	AddTextPrinterParameterized4(0, TEAM_PREVIEW_SMALL_FONT, x, TEAM_PREVIEW_LINE_2_Y + 1, 0, 0, sTeamPreviewTextColours, 0, text);
}

//Prints one entry's words at *x and moves *x past it; returns FALSE once the line is full.
//A font space is wider than the gap between entries, so words get a narrower gap of their own to keep each entry a unit
static bool8 TryPrintTeamPreviewWords(const u8* const* words, u8 count, u8* x)
{
	u32 i;
	u32 width = 0;

	for (i = 0; i < count; ++i)
		width += GetStringWidth(TEAM_PREVIEW_SMALL_FONT, words[i], 0) + (i > 0 ? TEAM_PREVIEW_WORD_GAP : 0);

	if (*x + width > TEAM_PREVIEW_DETAILS_MAX_X)
		return FALSE;

	for (i = 0; i < count; ++i)
	{
		PrintTeamPreviewDetail(words[i], *x);
		*x += GetStringWidth(TEAM_PREVIEW_SMALL_FONT, words[i], 0) + TEAM_PREVIEW_WORD_GAP;
	}

	*x += TEAM_PREVIEW_DETAIL_GAP - TEAM_PREVIEW_WORD_GAP;
	return TRUE;
}

static bool8 TryPrintTeamPreviewDetail(const u8* text, u8* x)
{
	u32 i;
	u8 buffer[40];
	const u8* words[6];
	u8 count = 1;
	u32 length = StringLength(text);

	if (length >= sizeof(buffer))
		return TryPrintTeamPreviewWords(&text, 1, x);

	StringCopy(buffer, text);
	words[0] = buffer;

	for (i = 0; i < length && count < NELEMS(words); ++i)
	{
		if (buffer[i] == 0x00) //Space
		{
			buffer[i] = EOS;
			words[count++] = &buffer[i + 1];
		}
	}

	return TryPrintTeamPreviewWords(words, count, x);
}

static s8 GetStatStageChange(u8 bank, u8 stat)
{
	return gBattleMons[bank].statStages[stat - 1] - 6;
}

static void BufferStatStageChange(u8* dst, s8 change)
{
	dst = StringCopy(dst, change > 0 ? gText_TeamPreviewStatUp : gText_TeamPreviewStatDown);
	ConvertIntToDecimalStringN(dst, change > 0 ? change : -change, STR_CONV_MODE_LEFT_ALIGN, 1);
}

//Stats that changed by the same amount share one entry, eg. "↑2 Atk SpA Spe". Boosts come first, biggest first
static bool8 TryPrintTeamPreviewStatChanges(u8 bank, u8* x)
{
	u32 i;
	s32 change;
	u8 amount[8];
	const u8* words[1 + NELEMS(sTeamPreviewStatOrder)];
	bool8 allMainSame = TRUE;
	s8 mainChange = GetStatStageChange(bank, sTeamPreviewStatOrder[0]);

	for (i = 1; i < NUM_MAIN_STATS; ++i)
	{
		if (GetStatStageChange(bank, sTeamPreviewStatOrder[i]) != mainChange)
			allMainSame = FALSE;
	}

	for (change = 6; change >= -6; --change)
	{
		u8 wordCount = 1;

		if (change == 0)
			continue;

		BufferStatStageChange(amount, change);
		words[0] = amount;

		for (i = 0; i < NELEMS(sTeamPreviewStatOrder); ++i)
		{
			if (GetStatStageChange(bank, sTeamPreviewStatOrder[i]) != change)
				continue;

			if (!allMainSame || i >= NUM_MAIN_STATS)
				words[wordCount++] = sTeamPreviewStatNames[i];
			else if (i == 0)
				words[wordCount++] = gText_TeamPreviewStatAll;
		}

		if (wordCount > 1 && !TryPrintTeamPreviewWords(words, wordCount, x))
			return FALSE;
	}

	return TRUE;
}

//Things the player has watched happen to a Pokemon: its item first, since it outlasts the rest, then for an active
//Pokemon its stat changes and the effects on it
static void PrintTeamPreviewDetailsLine(u8 slot)
{
	u8 entry[16];
	u8* ptr;
	u8 x = TEAM_PREVIEW_DETAILS_X;
	u8 bank = GetActiveEnemyBattlerForPartySlot(slot);

	if (IsEnemyItemRevealed(slot))
	{
		u8 itemName[32]; //CopyItemName copies unbounded; at least as roomy as the battle message expander's buffer
		u16 item = GetTeamPreviewHeldItem(slot);

		x = TEAM_PREVIEW_ITEM_TEXT_X;
		if (item == ITEM_NONE)
			TryPrintTeamPreviewDetail(gText_TeamPreviewNoItem, &x);
		else
		{
			CopyItemName(item, itemName);
			TryPrintTeamPreviewDetail(itemName, &x);
		}
	}

	if (bank >= MAX_BATTLERS_COUNT || !BATTLER_ALIVE(bank)) //Switching out clears all of it
		return;

	if (!TryPrintTeamPreviewStatChanges(bank, &x))
		return;

	if (IsDynamaxed(bank) && !TryPrintTeamPreviewDetail(gText_TeamPreviewDynamaxed, &x))
		return;
	if (gBattleMons[bank].status2 & STATUS2_SUBSTITUTE && !TryPrintTeamPreviewDetail(gText_TeamPreviewSubstitute, &x))
		return;
	if (gStatuses3[bank] & STATUS3_PERISH_SONG)
	{
		ptr = StringCopy(entry, gText_TeamPreviewPerish);
		*ptr++ = 0x00; //Space
		ConvertIntToDecimalStringN(ptr, gDisableStructs[bank].perishSongTimer, STR_CONV_MODE_LEFT_ALIGN, 1);
		if (!TryPrintTeamPreviewDetail(entry, &x))
			return;
	}
	if (gBattleMons[bank].status2 & STATUS2_CONFUSION && !TryPrintTeamPreviewDetail(gText_TeamPreviewConfused, &x))
		return;
	if (gDisableStructs[bank].tauntTimer > 0 && !TryPrintTeamPreviewDetail(gText_TeamPreviewTaunted, &x))
		return;
	if (gDisableStructs[bank].encoreTimer > 0 && !TryPrintTeamPreviewDetail(gText_TeamPreviewEncored, &x))
		return;
	if (gBattleMons[bank].status2 & STATUS2_INFATUATION && !TryPrintTeamPreviewDetail(gText_TeamPreviewInLove, &x))
		return;
	if (gStatuses3[bank] & STATUS3_LEECHSEED && !TryPrintTeamPreviewDetail(gText_TeamPreviewSeeded, &x))
		return;
	if (gBattleMons[bank].status2 & STATUS2_CURSED && !TryPrintTeamPreviewDetail(gText_TeamPreviewCursed, &x))
		return;
	if (gStatuses3[bank] & STATUS3_YAWN && !TryPrintTeamPreviewDetail(gText_TeamPreviewDrowsy, &x))
		return;
	if (gBattleMons[bank].status2 & (STATUS2_WRAPPED | STATUS2_ESCAPE_PREVENTION))
		TryPrintTeamPreviewDetail(gText_TeamPreviewTrapped, &x);
}

static u8 GetStatusBadgeFrame(u16 hp, u32 status)
{
	if (hp == 0)
		return STATUS_BADGE_FNT;
	if (status & STATUS1_SLEEP)
		return STATUS_BADGE_SLP;
	if (status & STATUS1_PSN_ANY) //No separate badly poisoned symbol
		return STATUS_BADGE_PSN;
	if (status & STATUS1_BURN)
		return STATUS_BADGE_BRN;
	if (status & STATUS1_FREEZE)
		return STATUS_BADGE_FRZ;
	if (status & STATUS1_PARALYSIS)
		return STATUS_BADGE_PAR;

	return STATUS_BADGE_NONE;
}

static void SetTeamPreviewIconAnimating(u8 slot, bool8 animate)
{
	u8 spriteId = gNewBS->teamPreview.iconSpriteIds[slot];

	if (spriteId >= MAX_SPRITES)
		return;

	struct Sprite* sprite = &gSprites[spriteId];

	if (animate && GetMonData(&gEnemyParty[slot], MON_DATA_HP, NULL) > 0) //Fainted ones stay still; the cursor marks them
		sprite->callback = SpriteCB_PokeIcon;
	else
	{
		sprite->callback = SpriteCallbackDummy;
		sprite->animCmdIndex = 0;
		sprite->animDelayCounter = 0;
		UpdateMonIconFrame(sprite); //Settle back on the first frame rather than freezing mid-hop
	}
}

static void PrintTeamPreviewText(const u8* text, u8 x, u8 y)
{
	AddTextPrinterParameterized4(0, TEAM_PREVIEW_FONT, x, y, 0, 0, sTeamPreviewTextColours, 0, text);
}

static void DrawTeamPreviewTypeWindow(const u8* types, u8 typeCount, bool8 showHPBar, u16 hp, u16 maxHP)
{
	u32 i;
	u8 windowId = gNewBS->teamPreview.typeWindowId;

	if (windowId == 0xFF)
		return;

	FillWindowPixelBuffer(windowId, PIXEL_FILL(TYPE_PLATE_BG_COLOUR));

	for (i = 0; i < typeCount; ++i) //Right-aligned
	{
		const struct MoveMenuInfoIcon* icon = &gMoveMenuInfoIcons[types[i] + 1];
		u8 x = TEAM_PREVIEW_TYPE_WINDOW_WIDTH - (typeCount - i) * TYPE_PLATE_WIDTH;

		//Colour key 0: each plate's bottom row is transparent and would otherwise show the battle background through the textbox
		BlitBitmapRectToWindowWithColorKey(windowId, SwSh_Type_IconsTiles + icon->offset * 32, 0, 0, 128, 128,
		                                   x, TEAM_PREVIEW_LINE_1_Y, icon->width, icon->height, 0);
	}

	u8 barEndX = (typeCount >= 3) ? HP_BAR_END_X_THREE_TYPES : HP_BAR_END_X;
	if (showHPBar)
		DrawTeamPreviewHPBar(windowId, hp, maxHP, barEndX, typeCount < 3);

	PutWindowTilemap(windowId); //After window 0's, which covers the same cells
	if (showHPBar)
		SwitchHPBarTilesPalette(barEndX);
	CopyWindowToVram(windowId, COPYWIN_BOTH);
}

static void ShowTeamPreviewDetails(u8 slot)
{
	u8 text[32];
	u8 types[3];
	u8 typeCount = 0;
	u8 badgeFrame = STATUS_BADGE_NONE;
	u8* ptr;
	u16 hp = 0, maxHP = 0;
	u32 status;
	bool8 revealed = CanShowEnemyMonIcon(slot);
	bool8 showItemIcon = FALSE;
	struct Pokemon* displayMon = GetTeamPreviewDisplayMon(slot);

	FillWindowPixelBuffer(0, PIXEL_FILL(TEXTBOX_BG_COLOUR));

	if (!revealed)
		PrintTeamPreviewText(gText_TeamPreviewUnknownMon, 2, TEAM_PREVIEW_LINE_1_Y);
	else
	{
		GetMonData(displayMon, MON_DATA_NICKNAME, text);
		StringGetEnd10(text);
		PrintTeamPreviewText(text, 2, TEAM_PREVIEW_LINE_1_Y);
		u8 levelX = 2 + GetStringWidth(TEAM_PREVIEW_FONT, text, 0) + 6;

		ptr = StringCopy(text, gText_TeamPreviewLv);
		ConvertIntToDecimalStringN(ptr, GetMonData(&gEnemyParty[slot], MON_DATA_LEVEL, NULL), STR_CONV_MODE_LEFT_ALIGN, 3);
		PrintTeamPreviewText(text, levelX, TEAM_PREVIEW_LINE_1_Y);

		showItemIcon = IsEnemyItemRevealed(slot); //"No item" gets the icon too
		GetTeamPreviewHPAndStatus(slot, &hp, &maxHP, &status);
		PrintTeamPreviewDetailsLine(slot);

		typeCount = GetTeamPreviewTypes(slot, displayMon, types);
		badgeFrame = GetStatusBadgeFrame(hp, status);
	}

	PutWindowTilemap(0);
	CopyWindowToVram(0, COPYWIN_GFX);
	DrawTeamPreviewTypeWindow(types, typeCount, revealed, hp, maxHP);

	u8 badgeSpriteId = gNewBS->teamPreview.statusSpriteId;
	if (badgeSpriteId < MAX_SPRITES)
	{
		struct Sprite* badge = &gSprites[badgeSpriteId];

		if (badgeFrame == STATUS_BADGE_NONE)
			badge->invisible = TRUE;
		else
		{
			badge->invisible = FALSE;
			badge->oam.tileNum = badge->data[0] + badgeFrame * ((32 / 8) * (8 / 8)); //data[0] holds the first frame's tile
			u8 artX = sTeamPreviewTypeWindowTemplate.tilemapLeft * 8 + (typeCount >= 3 ? STATUS_BADGE_X_THREE_TYPES : STATUS_BADGE_X);
			badge->pos1.x = artX - STATUS_BADGE_ART_X + (32 / 2);
			badge->pos1.y = sTeamPreviewTypeWindowTemplate.tilemapTop * 8 + HP_BAR_Y + HP_BAR_HEIGHT / 2; //Level with the HP bar
		}
	}

	if (gNewBS->teamPreview.itemSpriteId < MAX_SPRITES)
		gSprites[gNewBS->teamPreview.itemSpriteId].invisible = !showItemIcon;
}

static void SpriteCB_TeamPreviewCursor(struct Sprite* sprite)
{
	u8 slot = gNewBS->teamPreview.cursor;

	//Point just inside the icon's left edge; the gap to the previous icon is only 8px
	sprite->pos1.x = TEAM_PREVIEW_ICON_X(slot) - (32 / 2) + 4 - TEAM_PREVIEW_CURSOR_TIP_X + (32 / 2);
	sprite->pos1.y = TEAM_PREVIEW_ICON_Y(slot);

	//Bob back and forth like the raid intro's cursor
	if (sprite->data[1])
	{
		if (--sprite->data[0] == 0)
			sprite->data[1] = FALSE;
	}
	else if (++sprite->data[0] == 20)
		sprite->data[1] = TRUE;

	sprite->pos2.x = sprite->data[0] / 5 - 4;
}

static void SelectTeamPreviewSlot(u8 slot)
{
	SetTeamPreviewIconAnimating(gNewBS->teamPreview.cursor, FALSE);
	gNewBS->teamPreview.cursor = slot;
	SetTeamPreviewIconAnimating(slot, TRUE);
	ShowTeamPreviewDetails(slot);
}

static bool8 IsTeamPreviewSlotSelectable(u8 slot)
{
	return gNewBS->teamPreview.iconSpriteIds[slot] < MAX_SPRITES;
}

static u8 GetInitialTeamPreviewSlot(void)
{
	u32 i;
	u8 bank = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);

	if (!BATTLER_ALIVE(bank) && IS_DOUBLE_BATTLE)
		bank = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);

	if (IsTeamPreviewSlotSelectable(gBattlerPartyIndexes[bank]))
		return gBattlerPartyIndexes[bank];

	for (i = 0; i < PARTY_SIZE; ++i)
	{
		if (IsTeamPreviewSlotSelectable(i))
			return i;
	}

	return 0;
}

bool8 IsInBattleTeamPreviewReady(void)
{
	return gNewBS->teamPreview.ready;
}

void MoveInBattleTeamPreviewCursor(void)
{
	u32 i;
	u8 cursor = gNewBS->teamPreview.cursor;
	u8 row = cursor / 3;
	u8 col = cursor % 3;
	u8 newSlot = cursor;

	if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT))
	{
		u8 step = JOY_NEW(DPAD_LEFT) ? 2 : 1; //+2 is -1 mod 3

		for (i = 1; i < 3; ++i) //Wrap within the row, skipping empty slots
		{
			u8 slot = row * 3 + (col + step * i) % 3;
			if (IsTeamPreviewSlotSelectable(slot))
			{
				newSlot = slot;
				break;
			}
		}
	}
	else if (JOY_NEW(DPAD_UP | DPAD_DOWN))
	{
		u8 otherRow = row ^ 1;

		for (i = 0; i < 3 && newSlot == cursor; ++i) //Same column if possible, else the nearest filled one
		{
			if (col >= i && IsTeamPreviewSlotSelectable(otherRow * 3 + col - i))
				newSlot = otherRow * 3 + col - i;
			else if (col + i < 3 && IsTeamPreviewSlotSelectable(otherRow * 3 + col + i))
				newSlot = otherRow * 3 + col + i;
		}
	}

	if (newSlot != cursor)
	{
		PlaySE(SE_SELECT);
		SelectTeamPreviewSlot(newSlot);
	}
}

static void DestroyLingeringTypeIcons(void)
{
	u32 i;

	//Backing out of the move menu leaves them sliding away for a few frames, holding two palette slots
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse
		&& (gSprites[i].template->paletteTag == TYPE_ICON_TAG || gSprites[i].template->paletteTag == TYPE_ICON_TAG_2))
			DestroyTypeIcon(&gSprites[i]);
	}
}

static void Task_DisplayInBattleTeamPreview(u8 taskId)
{
	u32 i;
	s16 x, y;

	//Update Background
	gBattle_BG0_Y = 0; //Hide action selection - must go before creating icons! Causes sprite bugs otherwise
	gBattle_BG1_X = 0; //Fix bg offsets if necessary (gets messed up by some battle anims)
	gBattle_BG1_Y = 0;
	
	LZDecompressVram(TeamPreviewInBattleBgTiles, (void *)(BG_CHAR_ADDR(1)));
	LZDecompressVram(TeamPreviewInBattleBgMap, (void *)(BG_SCREEN_ADDR(28)));
	//LoadCompressedPalette(TeamPreviewInBattleBgPal, 0xF0, 32);

	REG_BG1CNT |= BGCNT_CHARBASE(1); //Original char base that isn't getting used for some reason
	REG_DISPCNT |= DISPCNT_BG1_ON; //Can't use ShowBg because that resets the charbase

	//Create Sprites
	LoadSpriteSheet(&gHeldItemSpriteSheet);
	LoadCompressedSpriteSheet(&sTeamPreviewFaintedMonIconSpriteSheet);
	LoadCompressedSpriteSheet(&sTeamPreviewStatusIconsSpriteSheet);
	LoadSpritePalette(&gHeldItemSpritePalette);

	//Doubles can fill all 16 sprite palettes, so the badge and cursor claim theirs before the optional darkened icon palettes
	DestroyLingeringTypeIcons();
	LoadCompressedSpriteSheet(&sTeamPreviewStatusBadgeSpriteSheet);
	LoadCompressedSpritePalette(&sTeamPreviewStatusBadgeSpritePalette);
	LoadCompressedSpriteSheet(&sTeamPreviewCursorSpriteSheet);
	LoadCompressedSpritePalette(&sTeamPreviewCursorSpritePalette);
	gNewBS->teamPreview.statusSpriteId = CreateSprite(&sTeamPreviewStatusBadgeTemplate, 0, 0, 0);
	if (gNewBS->teamPreview.statusSpriteId < MAX_SPRITES)
	{
		gSprites[gNewBS->teamPreview.statusSpriteId].invisible = TRUE;
		gSprites[gNewBS->teamPreview.statusSpriteId].data[0] = gSprites[gNewBS->teamPreview.statusSpriteId].oam.tileNum;
	}

	gNewBS->teamPreview.itemSpriteId = CreateSprite(&gHeldItemTemplate,
	                                                TEAM_PREVIEW_TEXTBOX_SCREEN_X + TEAM_PREVIEW_DETAILS_X + (8 / 2),
	                                                TEAM_PREVIEW_TEXTBOX_SCREEN_Y + TEAM_PREVIEW_LINE_2_Y + 5 + (8 / 2), 0); //Centred on the small font's capitals
	if (gNewBS->teamPreview.itemSpriteId < MAX_SPRITES)
		gSprites[gNewBS->teamPreview.itemSpriteId].invisible = TRUE;

	for (i = 0; i < 25; ++i) //Can't use LoadMonIconPalettes() because it loads 3 extra palettes into memory
		LoadMonIconPalette(i); //Pretty much guaranteed to load all palettes

	for (i = 0; i < PARTY_SIZE; ++i)
	{
		u16 species = GetMonData(&gEnemyParty[i], MON_DATA_SPECIES2, NULL);
		gNewBS->teamPreview.iconSpriteIds[i] = MAX_SPRITES;

		if (species != SPECIES_NONE && species != SPECIES_EGG)
		{
			if (!CanShowEnemyMonIcon(i))
				species = SPECIES_NONE; //Replace unrevealed icon with question mark
			else
			{
				struct Pokemon* displayMon = GetTeamPreviewDisplayMon(i);
				if (displayMon != &gEnemyParty[i])
					species = GetMonData(displayMon, MON_DATA_SPECIES, NULL);
			}

			u16 hp = GetMonData(&gEnemyParty[i], MON_DATA_HP, NULL);
			x = TEAM_PREVIEW_ICON_X(i);
			y = TEAM_PREVIEW_ICON_Y(i);

			LoadMonIconPalette(species); //On the off chance the palette didn't get loaded above
			u8 spriteId = CreateMonIcon(species, SpriteCallbackDummy, x, y, 1, GetMonData(&gEnemyParty[i], MON_DATA_PERSONALITY, NULL), FALSE); //Only the selected icon animates
			if (spriteId < MAX_SPRITES)
			{
				struct Sprite* sprite = &gSprites[spriteId];
				sprite->oam.priority = 0; //Above BG
				gNewBS->teamPreview.iconSpriteIds[i] = spriteId;

				if (species != SPECIES_NONE)
				{
					if (hp > 0)
					{
						if (IsEnemyItemRevealed(i) && GetTeamPreviewHeldItem(i) != ITEM_NONE)
						{
							x = (80 + (8 / 2)) + (40 * (i % 3)); //Based on the item icon positions on the summary screen
							y = (44 + (8 / 2)) + (40 * (i / 3));
							CreateSprite(&gHeldItemTemplate, x, y, 0);
						}

						u32 status = GetMonData(&gEnemyParty[i], MON_DATA_STATUS, NULL);
						if (status != 0)
						{
							x = (72 + (8 / 2)) + (40 * (i % 3));
							y = (44 + (8 / 2)) + (40 * (i / 3));
							spriteId = CreateSprite(&sStatusIconTemplate, x, y, 0);

							if (spriteId < MAX_SPRITES)
							{
								u8 tileNum = 0;

								if (status & STATUS1_POISON) //Not including Toxic
									tileNum = 1;
								else if (status & STATUS1_BURN)
									tileNum = 2;
								else if (status & STATUS1_FREEZE)
									tileNum = 3;
								else if (status & STATUS1_PARALYSIS)
									tileNum = 4;
								else if (status & STATUS1_TOXIC_POISON)
									tileNum = 5;

								gSprites[spriteId].oam.tileNum += (8 / 8) * (8 / 8) * tileNum; //Get the right status image
							}
						}
					}
					else
					{
						u8 darkPalSlot = LoadFaintedMonIconPalette(species);
						if (darkPalSlot != 0xFF) // Out of palette slots - leave it undarkened
							sprite->oam.paletteNum = darkPalSlot;

						/*u8 spriteId = CreateSprite(&sFaintedMonIconTemplate, x, y, 0);
						if (spriteId < MAX_SPRITES)
							gSprites[spriteId].oam.priority = 0; //Above everything*/
					}
				}
			}
		}
	}

	//Type plates are drawn with the menu elements palette. Its plate background colour becomes the textbox's
	//so the window blends in; the move menu reloads the palette whenever it opens
	LoadMenuElementsPalette(6 * 0x10, 1);
	LoadPalette(&gPlttBufferUnfaded[TEXTBOX_BG_COLOUR], 6 * 0x10 + TYPE_PLATE_BG_COLOUR, sizeof(u16));
	LoadTeamPreviewHPBarPalette();
	gNewBS->teamPreview.typeWindowId = AddWindow(&sTeamPreviewTypeWindowTemplate);

	gNewBS->teamPreview.cursor = GetInitialTeamPreviewSlot();
	SelectTeamPreviewSlot(gNewBS->teamPreview.cursor);
	u8 cursorSpriteId = CreateSprite(&sTeamPreviewCursorTemplate, 0, 0, 0); //Positions itself from the cursor slot
	if (cursorSpriteId < MAX_SPRITES)
	{
		gSprites[cursorSpriteId].oam.priority = 0; //Above the preview BG, like the icons
		gSprites[cursorSpriteId].callback(&gSprites[cursorSpriteId]); //Place it before its first frame is drawn
	}
	gNewBS->teamPreview.ready = TRUE;
	DestroyTask(taskId);
}

void DisplayInBattleTeamPreview(void)
{
	gNewBS->teamPreview.ready = FALSE;
	CreateTask(Task_DisplayInBattleTeamPreview, 0); //Hide sprites and then load the BG
}

void HideInBattleTeamPreview(void)
{
	u32 i;
	u8 pal0 = IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + 0); 
	u8 pal1 = IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + 1);
	u8 pal2 = IndexOfSpritePaletteTag(POKE_ICON_BASE_PAL_TAG + 2);
	u8 pal3 = IndexOfSpritePaletteTag(FAINTED_MON_ICON_PAL_TAG(0));
	u8 pal4 = IndexOfSpritePaletteTag(FAINTED_MON_ICON_PAL_TAG(1));
	u8 pal5 = IndexOfSpritePaletteTag(FAINTED_MON_ICON_PAL_TAG(2));

	//Hide BG
	gBattle_BG0_Y = 160; //Show action selection
	RequestDma3Fill(0, (void*)(BG_SCREEN_ADDR(28)), 0x1000, DMA3_32BIT); //Wipe tilemap (tiles don't need to be wiped)

	//Destroy Sprites
	for (i = 0; i < MAX_SPRITES; ++i)
	{
		if (gSprites[i].inUse)
		{
			if (gSprites[i].template->tileTag == GFX_TAG_TEAM_PREVIEW_STATUS_ICON
			|| gSprites[i].template->tileTag == GFX_TAG_TEAM_PREVIEW_STATUS_BADGE
			|| gSprites[i].template->tileTag == GFX_TAG_TEAM_PREVIEW_CURSOR
			|| gSprites[i].template->tileTag == GFX_TAG_FAINTED_TEAM_PREVIEW_ICON
			|| gSprites[i].template->tileTag == GFX_TAG_HELD_ITEM)
				DestroySprite(&gSprites[i]);
			else if (gSprites[i].oam.paletteNum == pal0
			|| gSprites[i].oam.paletteNum == pal1
			|| gSprites[i].oam.paletteNum == pal2
			|| gSprites[i].oam.paletteNum == pal3
			|| gSprites[i].oam.paletteNum == pal4
			|| gSprites[i].oam.paletteNum == pal5)
				DestroyMonIcon(&gSprites[i]);
		}
	}

	//Free Palettes
	FreeSpriteTilesByTag(GFX_TAG_HELD_ITEM);
	FreeSpriteTilesByTag(GFX_TAG_FAINTED_TEAM_PREVIEW_ICON);
	FreeSpriteTilesByTag(GFX_TAG_TEAM_PREVIEW_STATUS_ICON);
	FreeSpriteTilesByTag(GFX_TAG_TEAM_PREVIEW_STATUS_BADGE);
	FreeSpriteTilesByTag(GFX_TAG_TEAM_PREVIEW_CURSOR);
	FreeSpritePaletteByTag(GFX_TAG_HELD_ITEM);
	FreeSpritePaletteByTag(GFX_TAG_TEAM_PREVIEW_STATUS_BADGE);
	FreeSpritePaletteByTag(GFX_TAG_TEAM_PREVIEW_CURSOR);
	FreeMonIconPalettes();
	gNewBS->teamPreview.statusSpriteId = MAX_SPRITES;
	gNewBS->teamPreview.itemSpriteId = MAX_SPRITES;
	for (i = 0; i < PARTY_SIZE; ++i)
		gNewBS->teamPreview.iconSpriteIds[i] = MAX_SPRITES;

	//Remove the type plates, then restore the palette they patched
	if (gNewBS->teamPreview.typeWindowId != 0xFF)
	{
		RemoveWindow(gNewBS->teamPreview.typeWindowId);
		gNewBS->teamPreview.typeWindowId = 0xFF;
	}
	LoadMenuElementsPalette(6 * 0x10, 1);
	gNewBS->teamPreview.ready = FALSE;

	//Clear Textbox
	BattlePutTextOnWindow(gText_EmptyString, 0); //Wipes the old string
	CopyWindowToVram(0, COPYWIN_MAP); //Its tilemap also covered the type plates' cells
}
