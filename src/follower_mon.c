#include "defines.h"
#include "defines_battle.h"
#include "../include/event_object_movement.h"
#include "../include/field_player_avatar.h"
#include "../include/fieldmap.h"
#include "../include/overworld.h"
#include "../include/random.h"
#include "../include/script.h"
#include "../include/sound.h"
#include "../include/constants/event_object_movement_constants.h"
#include "../include/constants/event_objects.h"
#include "../include/constants/flags.h"
#include "../include/constants/maps.h"
#include "../include/constants/metatile_behaviors.h"
#include "../include/constants/pokemon.h"
#include "../include/constants/region_map_sections.h"

#include "../include/new/battle_util.h"
#include "../include/new/character_customization.h"
#include "../include/new/dynamic_ow_pals.h"
#include "../include/new/follow_me.h"
#include "../include/new/follower_mon.h"
#include "../include/new/sprite_tint.h"

/*
follower_mon.c
	The party's lead Pokemon walks behind the player. Movement, warps, doors and stairs are all handled by
	the Follow Me engine (follow_me.c); this file supplies the sprite and decides when the Pokemon is out.

	The sprite is a sheet of 6 frames (down x2, up x2, left x2) LZ77 compressed in ROM. There's no EWRAM to
	spare for decompressed frames, so the whole sheet is decompressed into OBJ VRAM under one tile tag and
	the event object addresses it as a sprite sheet. Every spawn path builds its sprite from
	GetEventObjectGraphicsInfo, so that's where a missing sheet gets loaded. Sprite resets (map loads,
	returning from menus) drop the tag, so a reload always shows the current lead.
*/

extern void sp0AF_DismountBicyle(void);
#define FldEff_UseFly ((bool8 (*)(void)) (0x8086E10 | 1))

// No EWRAM is free for this, so a Pokemon follower keeps its state in Follow Me fields that only an NPC
// follower uses (the NPC's flag and map template)
#define sShownSpecies (gFollowerState.flag)
#define sShownKey (gFollowerState.map.number)
#define sFollowDuringScript (gFollowerState.map.group)
#define KEY_IS_64 0x80
#define KEY_SHINY 0x40
#define KEY_TINT (PERSONALITY_TINT_MASK >> PERSONALITY_TINT_SHIFT)

#define SHEET_FRAMES 6
#define TILES_32 (32 * 32 / 64)
#define TILES_64 (64 * 64 / 64)
#define SHEET_SIZE_64 (TILES_64 * TILE_SIZE_4BPP * SHEET_FRAMES)

#define MAP_OFFSET 7
#define RECALL_BALL_LOCAL_ID 0xFD
#define RECALL_FRAMES 20
#define BATTLE_SLIDE_SPEED 4

#define LAPLAZ_GYM_MAP_GROUP 10
#define LAPLAZ_GYM_MAP_NUM 8
#define UTEYA_GYM_MAP_GROUP 14
#define UTEYA_GYM_MAP_NUM 9
#define FLAG_HIDE_UTEYA_GYM_COPYCAT 0x3C

#define MON_FOLLOWER_FLAGS (FOLLOWER_FLAG_CAN_BIKE | FOLLOWER_FLAG_CAN_LEAVE_ROUTE | FOLLOWER_FLAG_CAN_SURF \
                          | FOLLOWER_FLAG_CAN_WATERFALL | FOLLOWER_FLAG_CAN_DIVE | FOLLOWER_FLAG_CAN_ROCK_CLIMB)

#define gEventObjectBaseOam_32x32 ((const struct OamData*) 0x83A3718)
#define gEventObjectBaseOam_64x64 ((const struct OamData*) 0x83A3720)
#define gEventObjectSpriteOamTables_32x32 ((const struct SubspriteTable*) 0x83A37F0)
#define gEventObjectSpriteOamTables_64x64 ((const struct SubspriteTable*) 0x83A38D0)
#define sElevationToSubspriteTableNum ((const u8*) 0x83A708C)

//This file's functions:
static struct Pokemon* GetFollowerMon(void);
static const struct FollowerMonSpeciesInfo* GetFollowerMonSpeciesInfo(struct Pokemon* mon);
static bool8 IsSheet64(u16 sheet);
static u8 GetFollowerMonKey(struct Pokemon* mon, const struct FollowerMonSpeciesInfo* info);
static bool8 ShouldHaveMonFollower(void);
static void LoadFollowerMonSheet(void);
static void InitMonFollowerState(void);
static u8 SpawnFollowerMonObject(s16 x, s16 y, u8 elevation, u8 direction);
static void RefreshMonFollowerGraphics(void);
static void ShowRecallBall(struct EventObject* follower);
static void Task_RemoveRecallBall(u8 taskId);
static const u8* GetFollowerMonLine(u8 nature, u8 mapSec, u16 rand);
void SpriteCB_FollowerMonWaitForGfx(struct Sprite* sprite);
void SpriteCB_FollowerMonSlideIn(struct Sprite* sprite);

// Frame values are tile offsets into the sheet: frames 0-1 face down, 2-3 up, 4-5 left (flipped for right)
#define FOLLOWER_ANIMS(size, tiles) \
static const union AnimCmd sAnim_FaceSouth##size[] = {ANIMCMD_FRAME(0 * tiles, 16), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_FaceNorth##size[] = {ANIMCMD_FRAME(2 * tiles, 16), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_FaceWest##size[] = {ANIMCMD_FRAME(4 * tiles, 16), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_FaceEast##size[] = {ANIMCMD_FRAME(4 * tiles, 16, .hFlip = TRUE), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoSouth##size[] = {ANIMCMD_FRAME(0 * tiles, 8), ANIMCMD_FRAME(1 * tiles, 8), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoNorth##size[] = {ANIMCMD_FRAME(2 * tiles, 8), ANIMCMD_FRAME(3 * tiles, 8), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoWest##size[] = {ANIMCMD_FRAME(4 * tiles, 8), ANIMCMD_FRAME(5 * tiles, 8), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoEast##size[] = {ANIMCMD_FRAME(4 * tiles, 8, .hFlip = TRUE), ANIMCMD_FRAME(5 * tiles, 8, .hFlip = TRUE), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastSouth##size[] = {ANIMCMD_FRAME(0 * tiles, 4), ANIMCMD_FRAME(1 * tiles, 4), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastNorth##size[] = {ANIMCMD_FRAME(2 * tiles, 4), ANIMCMD_FRAME(3 * tiles, 4), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastWest##size[] = {ANIMCMD_FRAME(4 * tiles, 4), ANIMCMD_FRAME(5 * tiles, 4), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastEast##size[] = {ANIMCMD_FRAME(4 * tiles, 4, .hFlip = TRUE), ANIMCMD_FRAME(5 * tiles, 4, .hFlip = TRUE), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFasterSouth##size[] = {ANIMCMD_FRAME(0 * tiles, 2), ANIMCMD_FRAME(1 * tiles, 2), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFasterNorth##size[] = {ANIMCMD_FRAME(2 * tiles, 2), ANIMCMD_FRAME(3 * tiles, 2), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFasterWest##size[] = {ANIMCMD_FRAME(4 * tiles, 2), ANIMCMD_FRAME(5 * tiles, 2), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFasterEast##size[] = {ANIMCMD_FRAME(4 * tiles, 2, .hFlip = TRUE), ANIMCMD_FRAME(5 * tiles, 2, .hFlip = TRUE), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastestSouth##size[] = {ANIMCMD_FRAME(0 * tiles, 1), ANIMCMD_FRAME(1 * tiles, 1), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastestNorth##size[] = {ANIMCMD_FRAME(2 * tiles, 1), ANIMCMD_FRAME(3 * tiles, 1), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastestWest##size[] = {ANIMCMD_FRAME(4 * tiles, 1), ANIMCMD_FRAME(5 * tiles, 1), ANIMCMD_JUMP(0)}; \
static const union AnimCmd sAnim_GoFastestEast##size[] = {ANIMCMD_FRAME(4 * tiles, 1, .hFlip = TRUE), ANIMCMD_FRAME(5 * tiles, 1, .hFlip = TRUE), ANIMCMD_JUMP(0)}; \
static const union AnimCmd* const sAnimTable##size[] = \
{ \
	sAnim_FaceSouth##size, sAnim_FaceNorth##size, sAnim_FaceWest##size, sAnim_FaceEast##size, \
	sAnim_GoSouth##size, sAnim_GoNorth##size, sAnim_GoWest##size, sAnim_GoEast##size, \
	sAnim_GoFastSouth##size, sAnim_GoFastNorth##size, sAnim_GoFastWest##size, sAnim_GoFastEast##size, \
	sAnim_GoFasterSouth##size, sAnim_GoFasterNorth##size, sAnim_GoFasterWest##size, sAnim_GoFasterEast##size, \
	sAnim_GoFastestSouth##size, sAnim_GoFastestNorth##size, sAnim_GoFastestWest##size, sAnim_GoFastestEast##size, \
	/* The player's running slots, in case anything asks for them */ \
	sAnim_GoFastSouth##size, sAnim_GoFastNorth##size, sAnim_GoFastWest##size, sAnim_GoFastEast##size, \
};

FOLLOWER_ANIMS(32, TILES_32)
FOLLOWER_ANIMS(64, TILES_64)

#define FOLLOWER_GFX_INFO(px, oamPtr, subspritePtr) \
{ \
	.tileTag = FOLLOWER_MON_TILE_TAG, \
	.paletteTag1 = FOLLOWER_MON_PAL_TAG, \
	.paletteTag2 = 0x1102, \
	.size = px * px / 2, \
	.width = px, \
	.height = px, \
	.paletteSlot = 0, \
	.shadowSize = 1, \
	.inanimate = FALSE, \
	.disableReflectionPaletteLoad = FALSE, \
	.tracks = 1, \
	.gender = 0, \
	.oam = oamPtr, \
	.subspriteTables = subspritePtr, \
	.anims = sAnimTable##px, \
	.images = NULL, \
	.affineAnims = gDummySpriteAffineAnimTable, \
}

static const struct EventObjectGraphicsInfo sFollowerMonGfxInfo32 = FOLLOWER_GFX_INFO(32, gEventObjectBaseOam_32x32, gEventObjectSpriteOamTables_32x32);
static const struct EventObjectGraphicsInfo sFollowerMonGfxInfo64 = FOLLOWER_GFX_INFO(64, gEventObjectBaseOam_64x64, gEventObjectSpriteOamTables_64x64);

bool8 IsMonFollowerActive(void)
{
	return gFollowerState.inProgress && gFollowerState.gfxId == FOLLOWER_MON_GFX_ID;
}

bool8 IsNPCFollowerActive(void)
{
	return gFollowerState.inProgress && gFollowerState.gfxId != FOLLOWER_MON_GFX_ID;
}

//The buy screen redraws nearby objects as pseudo sprites, which can't use the follower's sheet-mode graphics or
//its dynamically patched palette, so NPCMartFix leaves it out
bool8 IsFollowerMonEventObject(struct EventObject* eventObj)
{
	return GetEventObjectGraphicsId(eventObj) == FOLLOWER_MON_GFX_ID;
}

// Same rule the battle uses to pick the first Pokemon sent out, so the follower is the one that slides in
static struct Pokemon* GetFollowerMon(void)
{
	for (u32 i = 0; i < PARTY_SIZE; ++i)
	{
		struct Pokemon* mon = &gPlayerParty[i];

		if (GetMonData(mon, MON_DATA_SPECIES, NULL) != SPECIES_NONE
		&& !GetMonData(mon, MON_DATA_IS_EGG, NULL)
		&& GetMonData(mon, MON_DATA_HP, NULL) != 0)
			return mon;
	}

	return NULL;
}

static const struct FollowerMonSpeciesInfo* GetFollowerMonSpeciesInfo(struct Pokemon* mon)
{
	u16 species;

	if (mon == NULL)
		return NULL;

	species = GetMonData(mon, MON_DATA_SPECIES, NULL);
	if (species >= NUM_SPECIES || gFollowerMonSpeciesInfo[species].sheet == 0)
		return NULL;

	return &gFollowerMonSpeciesInfo[species];
}

static const u8* GetSheetData(u16 sheet)
{
	return &gFollowerMonSheetData[gFollowerMonSheetOffsets[sheet - 1]];
}

static u32 GetSheetSize(u16 sheet)
{
	const u8* data = GetSheetData(sheet);
	return data[1] | (data[2] << 8) | (data[3] << 16); //From the LZ77 header
}

static bool8 IsSheet64(u16 sheet)
{
	return GetSheetSize(sheet) == SHEET_SIZE_64;
}

static u8 GetFollowerMonKey(struct Pokemon* mon, const struct FollowerMonSpeciesInfo* info)
{
	u8 key = (GetMonData(mon, MON_DATA_PERSONALITY, NULL) & PERSONALITY_TINT_MASK) >> PERSONALITY_TINT_SHIFT;

	if (IsMonShiny(mon))
		key |= KEY_SHINY;
	if (IsSheet64(info->sheet))
		key |= KEY_IS_64;

	return key;
}

static bool8 IsMonFollowerBlockedHere(void)
{
	//Story cutscenes and ceremonies that stage the player with people around them
	if (MAP_IS(ASCENSION_TOWER_CHAMPIONS_ROOM) || MAP_IS(ASCENSION_TOWER_HALL_OF_FAME)
	|| MAP_IS(EMPTY_WORLD_CARNELIDGE_VOLCANO_PEAK)
	|| (MAP_IS(CARNELIDGE_VOLCANO_PEAK) && !FlagGet(FLAG_COMPLETED_CARNELIDGE_VOLCANO_STORY))
	|| gSaveBlock1->location.mapGroup == MAP_GROUP(CREDITS_DAIMYN_CITY)) //The credits and history cutscene maps
		return TRUE;

	//The rotating floor tiles turn and push the player out from under the follower
	if (gSaveBlock1->location.mapGroup == LAPLAZ_GYM_MAP_GROUP && gSaveBlock1->location.mapNum == LAPLAZ_GYM_MAP_NUM)
		return TRUE;

	//The Uteya Gym copycat mirrors the player's steps while it's shown. The flag also hides NPCs on other maps
	return gSaveBlock1->location.mapGroup == UTEYA_GYM_MAP_GROUP
		&& gSaveBlock1->location.mapNum == UTEYA_GYM_MAP_NUM
		&& !FlagGet(FLAG_HIDE_UTEYA_GYM_COPYCAT);
}

static bool8 IsMonFollowerAllowed(void)
{
	return !FlagGet(FLAG_OPTIONS_FOLLOWER_POKEMON_OFF) && !IsNPCFollowerActive() && !IsMonFollowerBlockedHere();
}

static bool8 ShouldHaveMonFollower(void)
{
	return IsMonFollowerAllowed() && GetFollowerMonSpeciesInfo(GetFollowerMon()) != NULL;
}

const struct EventObjectGraphicsInfo* GetFollowerMonGraphicsInfo(void)
{
	if (IndexOfSpriteTileTag(FOLLOWER_MON_TILE_TAG) == 0xFF)
		LoadFollowerMonSheet();

	return (sShownKey & KEY_IS_64) ? &sFollowerMonGfxInfo64 : &sFollowerMonGfxInfo32;
}

static const struct FollowerMonSpeciesInfo* GetShownSpeciesInfo(void)
{
	if (sShownSpecies >= NUM_SPECIES || gFollowerMonSpeciesInfo[sShownSpecies].sheet == 0)
		return NULL;

	return &gFollowerMonSpeciesInfo[sShownSpecies];
}

static void LoadFollowerMonSheet(void)
{
	struct CompressedSpriteSheet sheet;
	struct Pokemon* mon = GetFollowerMon();
	const struct FollowerMonSpeciesInfo* info = GetFollowerMonSpeciesInfo(mon);

	if (info != NULL)
	{
		sShownSpecies = GetMonData(mon, MON_DATA_SPECIES, NULL);
		sShownKey = GetFollowerMonKey(mon, info);
	}
	else
	{
		//No lead to show (eg. a lost no-whiteout battle, before the script heals). The sheet must still load or
		//the respawned object keeps a stale spriteId, so keep the last Pokemon until MonFollower_Update decides
		info = GetShownSpeciesInfo();
		if (info == NULL)
			return;
	}

	sheet.data = GetSheetData(info->sheet);
	sheet.size = GetSheetSize(info->sheet);
	sheet.tag = FOLLOWER_MON_TILE_TAG;
	LoadCompressedSpriteSheet(&sheet);
}

//Called from PatchObjectPalette, so the dynamic palette system handles slots, reflections, weather and the DNS.
//Built from the shown species and key rather than the party, so it always matches the loaded sheet
void LoadFollowerMonPalette(u8 paletteSlot)
{
	u16 palette[16];
	const struct FollowerMonSpeciesInfo* info = GetShownSpeciesInfo();

	if (info == NULL)
		return;

	if (sShownKey & KEY_SHINY)
		CpuCopy16(gFollowerMonShinyPalettes[info->palette - 1], palette, sizeof(palette));
	else
		CpuCopy16(gFollowerMonPalettes[info->palette - 1], palette, sizeof(palette));

	TintPaletteByPersonality(palette, sShownSpecies, (sShownKey & KEY_TINT) << PERSONALITY_TINT_SHIFT); //Only the tint bits are read
	LoadPalette(palette, 0x100 + paletteSlot * 16, sizeof(palette));
	ApplyGlobalFieldPaletteTint(paletteSlot);
}

static void InitMonFollowerState(void)
{
	gFollowerState.inProgress = TRUE;
	gFollowerState.gfxId = FOLLOWER_MON_GFX_ID;
	gFollowerState.flags = MON_FOLLOWER_FLAGS;
	gFollowerState.script = EventScript_FollowerMon;
	gFollowerState.map.id = DEFAULT_FOLLOWER_LOCAL_ID;
	gFollowerState.currentSprite = 0;
	gFollowerState.delayedState = 0;
	gFollowerState.locked = FALSE;
	gFollowerState.createSurfBlob = 0;
	gFollowerState.comeOutDoorStairs = FALSE;
	sFollowDuringScript = FALSE;
}

static u8 SpawnFollowerMonObject(s16 x, s16 y, u8 elevation, u8 direction)
{
	u8 objId;
	struct EventObjectTemplate template = {0};

	template.localId = DEFAULT_FOLLOWER_LOCAL_ID;
	template.graphicsIdLowerByte = FOLLOWER_MON_GFX_ID & 0xFF;
	template.graphicsIdUpperByte = FOLLOWER_MON_GFX_ID >> 8;
	template.x = x - MAP_OFFSET;
	template.y = y - MAP_OFFSET;
	template.elevation = elevation;
	template.movementType = MOVEMENT_TYPE_NONE;

	objId = SpawnSpecialEventObject(&template);
	if (objId < EVENT_OBJECTS_COUNT)
		EventObjectTurn(&gEventObjects[objId], direction);

	return objId;
}

//Places the follower hidden on the player's tile; Follow Me reveals it the next time the player moves
static void SpawnHiddenOnPlayer(void)
{
	struct EventObject* player = &gEventObjects[gPlayerAvatar->eventObjectId];
	u8 objId = SpawnFollowerMonObject(player->currentCoords.x, player->currentCoords.y, player->currentElevation, player->facingDirection);

	if (objId >= EVENT_OBJECTS_COUNT)
	{
		gFollowerState.inProgress = FALSE; //Every object slot is taken
		return;
	}

	gFollowerState.objId = objId;
	gEventObjects[objId].invisible = TRUE;
	gFollowerState.warpEnd = TRUE;
	gFollowerState.log.x = player->currentCoords.x;
	gFollowerState.log.y = player->currentCoords.y;
}

//Called from CreateFollowerAvatar whenever a map loads with no NPC follower
void MonFollower_SpawnAvatar(void)
{
	if (!ShouldHaveMonFollower())
	{
		if (IsMonFollowerActive())
			gFollowerState.inProgress = FALSE;
		return;
	}

	if (!IsMonFollowerActive())
		InitMonFollowerState();

	sFollowDuringScript = FALSE;
	SpawnHiddenOnPlayer();
}

//For cutscenes that walk the player a short way. Lasts until the player next moves freely, the Pokemon is put
//away, or the map changes. Fly and Rock Climb stow first, so their own movements never get followed.
//A Pokemon that's already put away (special 0xAF, or hidden on the player since a warp) stays away: the
//PlayerWalk*_Return helpers ask for this, and 0xAF cutscenes reposition the player with them too
void FollowerMon_FollowDuringScript(void)
{
	if (IsMonFollowerActive() && !gEventObjects[gFollowerState.objId].invisible)
		sFollowDuringScript = TRUE;
}

bool8 MonFollower_ShouldFollowDuringScript(void)
{
	return IsMonFollowerActive() && sFollowDuringScript;
}

//Follow Me closes at most one tile per player step, so a gap left by a script that walked the player would never
//close. A ledge jump legitimately leaves a gap of 2 for one step, with the jump still pending in delayedState.
//The player's coords are still the pre-step tile here (FollowMe runs as the step is set, not as it moves)
static bool8 IsMonFollowerLeftBehind(void)
{
	struct EventObject* player = &gEventObjects[gPlayerAvatar->eventObjectId];
	struct EventObject* follower = &gEventObjects[gFollowerState.objId];
	s16 dx = follower->currentCoords.x - player->currentCoords.x;
	s16 dy = follower->currentCoords.y - player->currentCoords.y;

	if (gFollowerState.delayedState != 0)
		return FALSE;

	if (dx < 0) dx = -dx;
	if (dy < 0) dy = -dy;
	return dx + dy > 1;
}

//Called each time the player starts a movement outside of scripts, to pick up party and option changes
void MonFollower_Update(void)
{
	if (IsMonFollowerActive())
	{
		//Runs on every step, so the lead Pokemon is looked up once (each species read decrypts it)
		struct Pokemon* mon = NULL;
		const struct FollowerMonSpeciesInfo* info = NULL;

		if (!ScriptContext2_IsEnabled())
			sFollowDuringScript = FALSE;

		if (IsMonFollowerAllowed())
		{
			mon = GetFollowerMon();
			info = GetFollowerMonSpeciesInfo(mon);
		}

		if (info == NULL)
		{
			struct EventObject* follower = &gEventObjects[gFollowerState.objId];

			if (!follower->invisible)
				ShowRecallBall(follower);
			MonFollower_Remove();
			return;
		}

		if (info - gFollowerMonSpeciesInfo != sShownSpecies || GetFollowerMonKey(mon, info) != sShownKey) //info is indexed by species
			RefreshMonFollowerGraphics();

		if (IsMonFollowerActive() && IsMonFollowerLeftBehind())
			MonFollower_Stow(); //Follow Me reveals it on the player's tile this same step
	}
	else if (!gFollowerState.inProgress && ShouldHaveMonFollower())
	{
		InitMonFollowerState();
		SpawnHiddenOnPlayer();
	}
}

static void RefreshMonFollowerGraphics(void)
{
	struct EventObject* follower = &gEventObjects[gFollowerState.objId];
	s16 x = follower->currentCoords.x;
	s16 y = follower->currentCoords.y;
	u8 elevation = follower->currentElevation;
	u8 direction = follower->facingDirection;
	bool8 invisible = follower->invisible;
	u8 objId;

	RemoveEventObject(follower);
	FreeSpriteTilesByTag(FOLLOWER_MON_TILE_TAG);

	objId = SpawnFollowerMonObject(x, y, elevation, direction);
	if (objId >= EVENT_OBJECTS_COUNT)
	{
		gFollowerState.inProgress = FALSE;
		return;
	}

	gFollowerState.objId = objId;
	gEventObjects[objId].invisible = invisible;

	//Another sprite could still hold the old palette's slot, so reload it in place
	u8 palSlot = FindPalRef(PalTypeNPC, FOLLOWER_MON_PAL_TAG);
	if (palSlot != 0xFF)
		LoadFollowerMonPalette(palSlot);
}

void MonFollower_Remove(void)
{
	if (!IsMonFollowerActive())
		return;

	RemoveEventObject(&gEventObjects[gFollowerState.objId]);
	FreeSpriteTilesByTag(FOLLOWER_MON_TILE_TAG);
	gFollowerState.inProgress = FALSE;
	gFollowerState.gfxId = 0;
}

//Back in its Poke Ball until the player next moves on foot. A follower that was out leaves a Poke Ball on its
//tile for a moment, so it's seen going back rather than vanishing
void MonFollower_Stow(void)
{
	struct EventObject* player = &gEventObjects[gPlayerAvatar->eventObjectId];
	struct EventObject* follower;

	if (!IsMonFollowerActive())
		return;

	follower = &gEventObjects[gFollowerState.objId];
	if (!follower->invisible)
		ShowRecallBall(follower);

	follower->invisible = TRUE;
	gSprites[follower->spriteId].pos2.y = 0; //A step cut short can leave it mid-bob
	EventObjectClearHeldMovementIfActive(follower);
	MoveEventObjectToMapCoords(follower, player->currentCoords.x, player->currentCoords.y);
	gFollowerState.warpEnd = TRUE;
	gFollowerState.delayedState = 0;
	gFollowerState.comeOutDoorStairs = FALSE; //Else the next reveal replays a door exit wherever the player is
	sFollowDuringScript = FALSE;
}

//The Pokemon doesn't ride along on the bike, Surf or Dive
bool8 MonFollower_HandleStowed(void)
{
	if (!TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_BIKE | PLAYER_AVATAR_FLAG_SURFING | PLAYER_AVATAR_FLAG_UNDERWATER)
	&& gMapHeader.mapType != MAP_TYPE_UNDERWATER)
		return FALSE;

	MonFollower_Stow();
	return TRUE;
}

//Only the step actions the player can take on foot; the bike already stows it
static u8 GetPlayerStepDirection(u8 state)
{
	if (state >= MOVEMENT_ACTION_WALK_SLOWEST_DOWN && state <= MOVEMENT_ACTION_WALK_NORMAL_RIGHT)
		return (state - MOVEMENT_ACTION_WALK_SLOWEST_DOWN) % 4 + DIR_SOUTH;
	if (state >= MOVEMENT_ACTION_WALK_FAST_DOWN && state <= MOVEMENT_ACTION_WALK_FAST_RIGHT)
		return state - MOVEMENT_ACTION_WALK_FAST_DOWN + DIR_SOUTH;
	if (state >= MOVEMENT_ACTION_SLIDE_SLOW_DOWN && state <= MOVEMENT_ACTION_SLIDE_LEFT_FOOT_RIGHT)
		return (state - MOVEMENT_ACTION_SLIDE_SLOW_DOWN) % 4 + DIR_SOUTH;
	return DIR_NONE;
}

// Prevent the follower from appearing during spin tile movement. Reappears after hitting a stop tile
#define sSpinTileLock (gFollowerState.locked)

static bool8 IsSpinTileBehavior(u8 behavior)
{
	return behavior >= MB_SPIN_RIGHT && behavior <= MB_SPIN_DOWN;
}

//Warp pads (Pluto HQ) and fall warps (Forgotten Manse holes) take the player away as soon as they land, so the
//Pokemon goes back as the player steps on
bool8 MonFollower_HandleWarpPadStep(u8 state)
{
	struct EventObject* player = &gEventObjects[gPlayerAvatar->eventObjectId];
	u8 direction = GetPlayerStepDirection(state);
	s16 x = player->currentCoords.x;
	s16 y = player->currentCoords.y;

	if (direction != DIR_NONE)
		MoveCoords(direction, &x, &y);

	if (state >= MOVEMENT_ACTION_SPIN_PAD_DOWN && state <= MOVEMENT_ACTION_SPIN_PAD_RIGHT)
		sSpinTileLock = TRUE;
	else if (direction != DIR_NONE)
		sSpinTileLock = IsSpinTileBehavior(MapGridGetMetatileBehaviorAt(x, y)); //Put away on the way in

	if (sSpinTileLock)
	{
		MonFollower_Stow();
		return TRUE;
	}

	if (direction == DIR_NONE)
		return FALSE;

	switch (MapGridGetMetatileBehaviorAt(x, y)) {
		case MB_REGULAR_WARP:
		case MB_FALL_WARP:
			break;
		default:
			return FALSE;
	}

	MonFollower_Stow();
	return TRUE;
}

static void ShowRecallBall(struct EventObject* follower)
{
	struct EventObjectTemplate template = {0};
	u8 objId;

	template.localId = RECALL_BALL_LOCAL_ID;
	template.graphicsIdLowerByte = EVENT_OBJ_GFX_ITEM;
	template.x = follower->currentCoords.x - MAP_OFFSET;
	template.y = follower->currentCoords.y - MAP_OFFSET;
	template.elevation = follower->currentElevation;
	template.movementType = MOVEMENT_TYPE_NONE;
	objId = SpawnSpecialEventObject(&template);
	if (objId < EVENT_OBJECTS_COUNT)
	{
		u8 taskId = CreateTask(Task_RemoveRecallBall, 0x50);
		gTasks[taskId].data[0] = objId;
		gTasks[taskId].data[1] = 0;
		gTasks[taskId].data[2] = gSaveBlock1->location.mapNum;
		gTasks[taskId].data[3] = gSaveBlock1->location.mapGroup;
	}
}

static void Task_RemoveRecallBall(u8 taskId)
{
	s16* data = gTasks[taskId].data;
	struct EventObject* ball;

	if (++data[1] < RECALL_FRAMES)
		return;

	//The script may have warped away in the meantime, so make sure the slot still holds the ball
	ball = &gEventObjects[data[0]];
	if (ball->active && ball->localId == RECALL_BALL_LOCAL_ID
	&& ball->mapNum == data[2] && ball->mapGroup == data[3])
		RemoveEventObject(ball);

	DestroyTask(taskId);
}

//@Details: Dismounts the player from the bicycle and puts a following Pokemon back in its ball.
void sp0AF_DismountBicycleAndRecallFollower(void)
{
	sp0AF_DismountBicyle();
	MonFollower_Stow();
}

//Replaces the vanilla EventObjectUpdateSubpriority (0x8068340), which every object's sprite callback runs each frame.
//Elevation 0 tiles (stairs between floors) keep an object's old elevation, so a follower a step behind on the
//stairs stays on the old floor's OAM priority while the player is already on the new one. A 64x64 follower
//overlaps the player, so it got drawn on the wrong side. On those tiles it borrows the player's elevation.
//Borrowing a lower one would let a bridge it just stepped off cover it; metatile_layer_overrides.c raises that part.
void NewEventObjectUpdateSubpriority(struct EventObject* eventObj, struct Sprite* sprite)
{
	u8 elevation;

	if (eventObj->fixedPriority)
		return;

	elevation = eventObj->previousElevation;
	if (eventObj->currentElevation == 0 && IsMonFollowerActive() && eventObj == &gEventObjects[gFollowerState.objId])
	{
		elevation = gEventObjects[gPlayerAvatar->eventObjectId].previousElevation;
		sprite->oam.priority = ZCoordToPriority(elevation);
		sprite->subspriteTableNum = sElevationToSubspriteTableNum[elevation];
	}

	SetObjectSubpriorityByZCoord(elevation, sprite, 1);
}

//Replaces FldEff_UseFly's pointer in the Fly field effect script, which runs once the screen is back from the map
extern void TryMakeFlyOutInstant(void);
bool8 FldEff_UseFlyAndStowFollower(void)
{
	bool8 ret;

	MonFollower_Stow();
	ret = FldEff_UseFly();
	TryMakeFlyOutInstant();
	return ret;
}

//Vanilla Overworld_ResetStateAfterTeleport and Overworld_ResetStateAfterDigEscRope have identical bodies; both
//run on the field before the warp-out, so the Pokemon is recalled while the player is still on screen
void NewOverworld_ResetStateAfterDigEscRope(void)
{
	ResetInitialPlayerAvatarState();
	FlagClear(FLAG_SYS_ON_CYCLING_ROAD);
	VarSet(VAR_UNUSED_SEEMS_TO_RESET, 0);
	FlagClear(SYS_FLAGS + 0x2);
	FlagClear(FLAG_SYS_SAFARI_MODE);
	VarSet(VAR_MAP_SCENE_FUCHSIA_CITY_SAFARI_ZONE_ENTRANCE, 0);
	FlagClear(FLAG_SYS_STRENGTH_ACTIVE);
	FlagClear(FLAG_SYS_FLASH_ACTIVE);
	FlagClear(FLAG_0x808);
	VarSet(VAR_0x404D, 0);
	MonFollower_Stow();
}

void NewOverworld_ResetStateAfterTeleport(void)
{
	NewOverworld_ResetStateAfterDigEscRope();
}

//Holds the player's [BUFFER1] while the follower's message borrows it. gStringVar1 is 32 bytes, exactly the
//size of a task's data, and there's no spare EWRAM to keep it in otherwise
static void Task_HoldStringVar1(unusedArg u8 taskId)
{
}

static void SaveStringVar1(void)
{
	u8 taskId = CreateTask(Task_HoldStringVar1, 0xFF);

	//CreateTask returns 0 rather than a failure value when every slot is taken
	if (gTasks[taskId].func == Task_HoldStringVar1)
		memcpy(gTasks[taskId].data, gStringVar1, sizeof(gTasks[taskId].data));
}

void FollowerMon_RestoreStringVar1(void)
{
	u8 taskId = FindTaskIdByFunc(Task_HoldStringVar1);

	if (taskId == 0xFF)
		return;

	memcpy(gStringVar1, gTasks[taskId].data, sizeof(gTasks[taskId].data));
	DestroyTask(taskId);
}

void FollowerMon_PlayCry(void)
{
	struct Pokemon* mon = GetFollowerMon();

	if (mon == NULL)
		return;

	SaveStringVar1();
	GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
	StringGetEnd10(gStringVar1);
	PlayCry1(GetMonData(mon, MON_DATA_SPECIES, NULL), 0);
}

// Natures are classified under 6 personality archetypes, which determine the lines they say.
enum FollowerPersonality
{
	PERSONALITY_BRAVE,
	PERSONALITY_CAUTIOUS,
	PERSONALITY_SWEET,
	PERSONALITY_PLAYFUL,
	PERSONALITY_CALM,
	PERSONALITY_MISCHIEVOUS,
	NUM_PERSONALITIES
};

enum FollowerLineTheme
{
	THEME_GENERIC, // Any area not listed in sMapSecThemes

	// Towns and cities
	THEME_ANTHRA_TOWN,
	THEME_OLENIC_TOWN,
	THEME_RHODANZI_CITY,
	THEME_FERROX_VILLAGE,
	THEME_HELEO_CITY,
	THEME_DAIMYN_CITY,
	THEME_LAPLAZ_TOWN,
	THEME_BRUCCIE_VILLAGE,
	THEME_EMRALDIN_QUAY,
	THEME_TSARVOSA_CITY,
	THEME_UTEYA_VILLAGE,
	THEME_BATTLE_FRONTIER,
	
	// Dungeons and landmarks
	THEME_VARISI_FOREST,
	THEME_RUBARR_DESERT,
	THEME_TORMA_CAVE,
	THEME_HELEO_RANCH,
	THEME_FORGOTTEN_MANSE,
	THEME_LAKE_LAPLAZ,
	THEME_PERADON_FOREST,
	THEME_CALICIN_BAY,
	THEME_CARNELIDGE_VOLCANO,
	THEME_SEPPIRE_COVE,
	THEME_ORICHELLE_GARDEN,
	THEME_MIMMETT_JUNGLE,
	THEME_VICTORY_ROAD,
	THEME_HESSON_PASS,
	THEME_UTEYAN_RUINS,
	THEME_ASCENSION_TOWER,
	THEME_DAIMYN_FACTORY,
	THEME_PLUTO_HQ,
	THEME_SCALDING_SPA,
	THEME_TREASURE_BEACH, // Not necessary but why not
	THEME_ULTRA_SPACE,

	// Routes, grouped by terrain
	THEME_GRASSY_ROUTE,
	THEME_CLIFFY_ROUTE,
	THEME_RIVER_ROUTE,
	THEME_MOUNTAIN_ROUTE,
	THEME_BEACH_ROUTE,
	THEME_OCEAN_ROUTE,
	THEME_MARSH_ROUTE,
	THEME_SNOWY_ROUTE,
	NUM_LINE_THEMES
};

struct FollowerLinePool
{
	const u8* const* lines;
	u8 count;
};

#define LINES(...) {(const u8* const[]) {__VA_ARGS__}, ARRAY_COUNT(((const u8* const[]) {__VA_ARGS__}))}
#define NO_LINES {NULL, 0}

static const u8 sNaturePersonalities[NUM_NATURES] =
{
	[NATURE_BRAVE] = PERSONALITY_BRAVE,
	[NATURE_ADAMANT] = PERSONALITY_BRAVE,
	[NATURE_BOLD] = PERSONALITY_BRAVE,
	[NATURE_HARDY] = PERSONALITY_BRAVE,
	[NATURE_TIMID] = PERSONALITY_CAUTIOUS,
	[NATURE_CAREFUL] = PERSONALITY_CAUTIOUS,
	[NATURE_MODEST] = PERSONALITY_CAUTIOUS,
	[NATURE_BASHFUL] = PERSONALITY_CAUTIOUS,
	[NATURE_GENTLE] = PERSONALITY_SWEET,
	[NATURE_LONELY] = PERSONALITY_SWEET,
	[NATURE_MILD] = PERSONALITY_SWEET,
	[NATURE_DOCILE] = PERSONALITY_SWEET,
	[NATURE_JOLLY] = PERSONALITY_PLAYFUL,
	[NATURE_NAIVE] = PERSONALITY_PLAYFUL,
	[NATURE_IMPISH] = PERSONALITY_PLAYFUL,
	[NATURE_HASTY] = PERSONALITY_PLAYFUL,
	[NATURE_RELAXED] = PERSONALITY_CALM,
	[NATURE_CALM] = PERSONALITY_CALM,
	[NATURE_QUIET] = PERSONALITY_CALM,
	[NATURE_SERIOUS] = PERSONALITY_CALM,
	[NATURE_NAUGHTY] = PERSONALITY_MISCHIEVOUS,
	[NATURE_RASH] = PERSONALITY_MISCHIEVOUS,
	[NATURE_SASSY] = PERSONALITY_MISCHIEVOUS,
	[NATURE_LAX] = PERSONALITY_MISCHIEVOUS,
	[NATURE_QUIRKY] = PERSONALITY_MISCHIEVOUS,
};

// Interiors match their area's MAPSEC, so a town's Pokemon Center gets the town's lines.
// The route rest houses (MAPSEC_ROUTE_12/13_REST_HOUSE) stay on GENERIC.
static const u8 sMapSecThemes[MAPSEC_NONE + 1] =
{
	[MAPSEC_ANTHRA_TOWN] = THEME_ANTHRA_TOWN,
	[MAPSEC_OLENIC_TOWN] = THEME_OLENIC_TOWN,
	[MAPSEC_RHODANZI_CITY] = THEME_RHODANZI_CITY,
	[MAPSEC_FERROX_VILLAGE] = THEME_FERROX_VILLAGE,
	[MAPSEC_HELEO_CITY] = THEME_HELEO_CITY,
	[MAPSEC_DAIMYN_CITY] = THEME_DAIMYN_CITY,
	[MAPSEC_LAPLAZ_TOWN] = THEME_LAPLAZ_TOWN,
	[MAPSEC_BRUCCIE_VILLAGE] = THEME_BRUCCIE_VILLAGE,
	[MAPSEC_EMRALDIN_QUAY] = THEME_EMRALDIN_QUAY,
	[MAPSEC_TSARVOSA_CITY] = THEME_TSARVOSA_CITY,
	[MAPSEC_UTEYA_VILLAGE] = THEME_UTEYA_VILLAGE,
	[MAPSEC_BATTLE_FRONTIER] = THEME_BATTLE_FRONTIER,
	[MAPSEC_VARISI_FOREST] = THEME_VARISI_FOREST,
	[MAPSEC_RUBARR_DESERT] = THEME_RUBARR_DESERT,
	[MAPSEC_TORMA_CAVE] = THEME_TORMA_CAVE,
	[MAPSEC_HELEO_RANCH] = THEME_HELEO_RANCH,
	[MAPSEC_FORGOTTEN_MANSE] = THEME_FORGOTTEN_MANSE,
	[MAPSEC_LAKE_LAPLAZ] = THEME_LAKE_LAPLAZ,
	[MAPSEC_PERADON_FOREST] = THEME_PERADON_FOREST,
	[MAPSEC_CALICIN_BAY] = THEME_CALICIN_BAY,
	[MAPSEC_CARNELIDGE_VOLCANO] = THEME_CARNELIDGE_VOLCANO,
	[MAPSEC_SEPPIRE_COVE] = THEME_SEPPIRE_COVE,
	[MAPSEC_ORICHELLE_GARDEN] = THEME_ORICHELLE_GARDEN,
	[MAPSEC_MIMMETT_JUNGLE] = THEME_MIMMETT_JUNGLE,
	[MAPSEC_VICTORY_ROAD] = THEME_VICTORY_ROAD,
	[MAPSEC_HESSON_PASS] = THEME_HESSON_PASS,
	[MAPSEC_UTEYAN_RUINS] = THEME_UTEYAN_RUINS,
	[MAPSEC_ASCENSION_TOWER] = THEME_ASCENSION_TOWER,
	[MAPSEC_DAIMYN_FACTORY] = THEME_DAIMYN_FACTORY,
	[MAPSEC_PLUTO_HQ] = THEME_PLUTO_HQ,
	[MAPSEC_SCALDING_SPA] = THEME_SCALDING_SPA,
	[MAPSEC_TREASURE_BEACH] = THEME_TREASURE_BEACH,
	[MAPSEC_SECRET_TRAIL] = THEME_GRASSY_ROUTE,
	[MAPSEC_ULTRA_SPACE] = THEME_ULTRA_SPACE,
	[MAPSEC_ROUTE_1] = THEME_BEACH_ROUTE,
	[MAPSEC_ROUTE_2] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_3] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_4] = THEME_CLIFFY_ROUTE,
	[MAPSEC_ROUTE_5] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_6] = THEME_RIVER_ROUTE,
	[MAPSEC_ROUTE_7] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_8] = THEME_MARSH_ROUTE,
	[MAPSEC_ROUTE_9] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_10] = THEME_RIVER_ROUTE,
	[MAPSEC_ROUTE_11_SOUTH] = THEME_MOUNTAIN_ROUTE,
	[MAPSEC_ROUTE_11_NORTH] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_12_EAST] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_12_WEST] = THEME_SNOWY_ROUTE,
	[MAPSEC_ROUTE_13] = THEME_MOUNTAIN_ROUTE,
	[MAPSEC_ROUTE_14] = THEME_OCEAN_ROUTE,
	[MAPSEC_ROUTE_15_NORTH] = THEME_OCEAN_ROUTE,
	[MAPSEC_ROUTE_15_SOUTH] = THEME_OCEAN_ROUTE,
	[MAPSEC_ROUTE_16] = THEME_OCEAN_ROUTE,
	[MAPSEC_ROUTE_17] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_18] = THEME_BEACH_ROUTE,
	[MAPSEC_ROUTE_19] = THEME_BEACH_ROUTE,
	[MAPSEC_ROUTE_20] = THEME_MARSH_ROUTE,
	[MAPSEC_ROUTE_21] = THEME_MOUNTAIN_ROUTE,
	[MAPSEC_ROUTE_22] = THEME_GRASSY_ROUTE,
	[MAPSEC_ROUTE_23] = THEME_BEACH_ROUTE,
	[MAPSEC_ROUTE_24] = THEME_CLIFFY_ROUTE,
};

extern const u8 gText_FollowerMon_Generic_Brave_1[], gText_FollowerMon_Generic_Brave_2[], gText_FollowerMon_Generic_Brave_3[];
extern const u8 gText_FollowerMon_Generic_Cautious_1[], gText_FollowerMon_Generic_Cautious_2[], gText_FollowerMon_Generic_Cautious_3[];
extern const u8 gText_FollowerMon_Generic_Sweet_1[], gText_FollowerMon_Generic_Sweet_2[], gText_FollowerMon_Generic_Sweet_3[];
extern const u8 gText_FollowerMon_Generic_Playful_1[], gText_FollowerMon_Generic_Playful_2[], gText_FollowerMon_Generic_Playful_3[];
extern const u8 gText_FollowerMon_Generic_Calm_1[], gText_FollowerMon_Generic_Calm_2[], gText_FollowerMon_Generic_Calm_3[];
extern const u8 gText_FollowerMon_Generic_Mischievous_1[], gText_FollowerMon_Generic_Mischievous_2[], gText_FollowerMon_Generic_Mischievous_3[];
extern const u8 gText_FollowerMon_AnthraTown_Brave_1[], gText_FollowerMon_AnthraTown_Brave_2[], gText_FollowerMon_AnthraTown_Brave_3[];
extern const u8 gText_FollowerMon_AnthraTown_Cautious_1[], gText_FollowerMon_AnthraTown_Cautious_2[], gText_FollowerMon_AnthraTown_Cautious_3[];
extern const u8 gText_FollowerMon_AnthraTown_Sweet_1[], gText_FollowerMon_AnthraTown_Sweet_2[], gText_FollowerMon_AnthraTown_Sweet_3[];
extern const u8 gText_FollowerMon_AnthraTown_Playful_1[], gText_FollowerMon_AnthraTown_Playful_2[], gText_FollowerMon_AnthraTown_Playful_3[];
extern const u8 gText_FollowerMon_AnthraTown_Calm_1[], gText_FollowerMon_AnthraTown_Calm_2[], gText_FollowerMon_AnthraTown_Calm_3[];
extern const u8 gText_FollowerMon_AnthraTown_Mischievous_1[], gText_FollowerMon_AnthraTown_Mischievous_2[], gText_FollowerMon_AnthraTown_Mischievous_3[];
extern const u8 gText_FollowerMon_OlenicTown_Brave_1[], gText_FollowerMon_OlenicTown_Brave_2[], gText_FollowerMon_OlenicTown_Brave_3[];
extern const u8 gText_FollowerMon_OlenicTown_Cautious_1[], gText_FollowerMon_OlenicTown_Cautious_2[], gText_FollowerMon_OlenicTown_Cautious_3[];
extern const u8 gText_FollowerMon_OlenicTown_Sweet_1[], gText_FollowerMon_OlenicTown_Sweet_2[], gText_FollowerMon_OlenicTown_Sweet_3[];
extern const u8 gText_FollowerMon_OlenicTown_Playful_1[], gText_FollowerMon_OlenicTown_Playful_2[], gText_FollowerMon_OlenicTown_Playful_3[];
extern const u8 gText_FollowerMon_OlenicTown_Calm_1[], gText_FollowerMon_OlenicTown_Calm_2[], gText_FollowerMon_OlenicTown_Calm_3[];
extern const u8 gText_FollowerMon_OlenicTown_Mischievous_1[], gText_FollowerMon_OlenicTown_Mischievous_2[], gText_FollowerMon_OlenicTown_Mischievous_3[];
extern const u8 gText_FollowerMon_RhodanziCity_Brave_1[], gText_FollowerMon_RhodanziCity_Brave_2[], gText_FollowerMon_RhodanziCity_Brave_3[];
extern const u8 gText_FollowerMon_RhodanziCity_Cautious_1[], gText_FollowerMon_RhodanziCity_Cautious_2[], gText_FollowerMon_RhodanziCity_Cautious_3[];
extern const u8 gText_FollowerMon_RhodanziCity_Sweet_1[], gText_FollowerMon_RhodanziCity_Sweet_2[], gText_FollowerMon_RhodanziCity_Sweet_3[];
extern const u8 gText_FollowerMon_RhodanziCity_Playful_1[], gText_FollowerMon_RhodanziCity_Playful_2[], gText_FollowerMon_RhodanziCity_Playful_3[];
extern const u8 gText_FollowerMon_RhodanziCity_Calm_1[], gText_FollowerMon_RhodanziCity_Calm_2[], gText_FollowerMon_RhodanziCity_Calm_3[];
extern const u8 gText_FollowerMon_RhodanziCity_Mischievous_1[], gText_FollowerMon_RhodanziCity_Mischievous_2[], gText_FollowerMon_RhodanziCity_Mischievous_3[];
extern const u8 gText_FollowerMon_FerroxVillage_Brave_1[], gText_FollowerMon_FerroxVillage_Brave_2[], gText_FollowerMon_FerroxVillage_Brave_3[];
extern const u8 gText_FollowerMon_FerroxVillage_Cautious_1[], gText_FollowerMon_FerroxVillage_Cautious_2[], gText_FollowerMon_FerroxVillage_Cautious_3[];
extern const u8 gText_FollowerMon_FerroxVillage_Sweet_1[], gText_FollowerMon_FerroxVillage_Sweet_2[], gText_FollowerMon_FerroxVillage_Sweet_3[];
extern const u8 gText_FollowerMon_FerroxVillage_Playful_1[], gText_FollowerMon_FerroxVillage_Playful_2[], gText_FollowerMon_FerroxVillage_Playful_3[];
extern const u8 gText_FollowerMon_FerroxVillage_Calm_1[], gText_FollowerMon_FerroxVillage_Calm_2[], gText_FollowerMon_FerroxVillage_Calm_3[];
extern const u8 gText_FollowerMon_FerroxVillage_Mischievous_1[], gText_FollowerMon_FerroxVillage_Mischievous_2[], gText_FollowerMon_FerroxVillage_Mischievous_3[];
extern const u8 gText_FollowerMon_HeleoCity_Brave_1[], gText_FollowerMon_HeleoCity_Brave_2[], gText_FollowerMon_HeleoCity_Brave_3[];
extern const u8 gText_FollowerMon_HeleoCity_Cautious_1[], gText_FollowerMon_HeleoCity_Cautious_2[], gText_FollowerMon_HeleoCity_Cautious_3[];
extern const u8 gText_FollowerMon_HeleoCity_Sweet_1[], gText_FollowerMon_HeleoCity_Sweet_2[], gText_FollowerMon_HeleoCity_Sweet_3[];
extern const u8 gText_FollowerMon_HeleoCity_Playful_1[], gText_FollowerMon_HeleoCity_Playful_2[], gText_FollowerMon_HeleoCity_Playful_3[];
extern const u8 gText_FollowerMon_HeleoCity_Calm_1[], gText_FollowerMon_HeleoCity_Calm_2[], gText_FollowerMon_HeleoCity_Calm_3[];
extern const u8 gText_FollowerMon_HeleoCity_Mischievous_1[], gText_FollowerMon_HeleoCity_Mischievous_2[], gText_FollowerMon_HeleoCity_Mischievous_3[];
extern const u8 gText_FollowerMon_DaimynCity_Brave_1[], gText_FollowerMon_DaimynCity_Brave_2[], gText_FollowerMon_DaimynCity_Brave_3[];
extern const u8 gText_FollowerMon_DaimynCity_Cautious_1[], gText_FollowerMon_DaimynCity_Cautious_2[], gText_FollowerMon_DaimynCity_Cautious_3[];
extern const u8 gText_FollowerMon_DaimynCity_Sweet_1[], gText_FollowerMon_DaimynCity_Sweet_2[], gText_FollowerMon_DaimynCity_Sweet_3[];
extern const u8 gText_FollowerMon_DaimynCity_Playful_1[], gText_FollowerMon_DaimynCity_Playful_2[], gText_FollowerMon_DaimynCity_Playful_3[];
extern const u8 gText_FollowerMon_DaimynCity_Calm_1[], gText_FollowerMon_DaimynCity_Calm_2[], gText_FollowerMon_DaimynCity_Calm_3[];
extern const u8 gText_FollowerMon_DaimynCity_Mischievous_1[], gText_FollowerMon_DaimynCity_Mischievous_2[], gText_FollowerMon_DaimynCity_Mischievous_3[];
extern const u8 gText_FollowerMon_LaplazTown_Brave_1[], gText_FollowerMon_LaplazTown_Brave_2[], gText_FollowerMon_LaplazTown_Brave_3[];
extern const u8 gText_FollowerMon_LaplazTown_Cautious_1[], gText_FollowerMon_LaplazTown_Cautious_2[], gText_FollowerMon_LaplazTown_Cautious_3[];
extern const u8 gText_FollowerMon_LaplazTown_Sweet_1[], gText_FollowerMon_LaplazTown_Sweet_2[], gText_FollowerMon_LaplazTown_Sweet_3[];
extern const u8 gText_FollowerMon_LaplazTown_Playful_1[], gText_FollowerMon_LaplazTown_Playful_2[], gText_FollowerMon_LaplazTown_Playful_3[];
extern const u8 gText_FollowerMon_LaplazTown_Calm_1[], gText_FollowerMon_LaplazTown_Calm_2[], gText_FollowerMon_LaplazTown_Calm_3[];
extern const u8 gText_FollowerMon_LaplazTown_Mischievous_1[], gText_FollowerMon_LaplazTown_Mischievous_2[], gText_FollowerMon_LaplazTown_Mischievous_3[];
extern const u8 gText_FollowerMon_BruccieVillage_Brave_1[], gText_FollowerMon_BruccieVillage_Brave_2[], gText_FollowerMon_BruccieVillage_Brave_3[];
extern const u8 gText_FollowerMon_BruccieVillage_Cautious_1[], gText_FollowerMon_BruccieVillage_Cautious_2[], gText_FollowerMon_BruccieVillage_Cautious_3[];
extern const u8 gText_FollowerMon_BruccieVillage_Sweet_1[], gText_FollowerMon_BruccieVillage_Sweet_2[], gText_FollowerMon_BruccieVillage_Sweet_3[];
extern const u8 gText_FollowerMon_BruccieVillage_Playful_1[], gText_FollowerMon_BruccieVillage_Playful_2[], gText_FollowerMon_BruccieVillage_Playful_3[];
extern const u8 gText_FollowerMon_BruccieVillage_Calm_1[], gText_FollowerMon_BruccieVillage_Calm_2[], gText_FollowerMon_BruccieVillage_Calm_3[];
extern const u8 gText_FollowerMon_BruccieVillage_Mischievous_1[], gText_FollowerMon_BruccieVillage_Mischievous_2[], gText_FollowerMon_BruccieVillage_Mischievous_3[];
extern const u8 gText_FollowerMon_EmraldinQuay_Brave_1[], gText_FollowerMon_EmraldinQuay_Brave_2[], gText_FollowerMon_EmraldinQuay_Brave_3[];
extern const u8 gText_FollowerMon_EmraldinQuay_Cautious_1[], gText_FollowerMon_EmraldinQuay_Cautious_2[], gText_FollowerMon_EmraldinQuay_Cautious_3[];
extern const u8 gText_FollowerMon_EmraldinQuay_Sweet_1[], gText_FollowerMon_EmraldinQuay_Sweet_2[], gText_FollowerMon_EmraldinQuay_Sweet_3[];
extern const u8 gText_FollowerMon_EmraldinQuay_Playful_1[], gText_FollowerMon_EmraldinQuay_Playful_2[], gText_FollowerMon_EmraldinQuay_Playful_3[];
extern const u8 gText_FollowerMon_EmraldinQuay_Calm_1[], gText_FollowerMon_EmraldinQuay_Calm_2[], gText_FollowerMon_EmraldinQuay_Calm_3[];
extern const u8 gText_FollowerMon_EmraldinQuay_Mischievous_1[], gText_FollowerMon_EmraldinQuay_Mischievous_2[], gText_FollowerMon_EmraldinQuay_Mischievous_3[];
extern const u8 gText_FollowerMon_TsarvosaCity_Brave_1[], gText_FollowerMon_TsarvosaCity_Brave_2[], gText_FollowerMon_TsarvosaCity_Brave_3[];
extern const u8 gText_FollowerMon_TsarvosaCity_Cautious_1[], gText_FollowerMon_TsarvosaCity_Cautious_2[], gText_FollowerMon_TsarvosaCity_Cautious_3[];
extern const u8 gText_FollowerMon_TsarvosaCity_Sweet_1[], gText_FollowerMon_TsarvosaCity_Sweet_2[], gText_FollowerMon_TsarvosaCity_Sweet_3[];
extern const u8 gText_FollowerMon_TsarvosaCity_Playful_1[], gText_FollowerMon_TsarvosaCity_Playful_2[], gText_FollowerMon_TsarvosaCity_Playful_3[];
extern const u8 gText_FollowerMon_TsarvosaCity_Calm_1[], gText_FollowerMon_TsarvosaCity_Calm_2[], gText_FollowerMon_TsarvosaCity_Calm_3[];
extern const u8 gText_FollowerMon_TsarvosaCity_Mischievous_1[], gText_FollowerMon_TsarvosaCity_Mischievous_2[], gText_FollowerMon_TsarvosaCity_Mischievous_3[];
extern const u8 gText_FollowerMon_UteyaVillage_Brave_1[], gText_FollowerMon_UteyaVillage_Brave_2[], gText_FollowerMon_UteyaVillage_Brave_3[];
extern const u8 gText_FollowerMon_UteyaVillage_Cautious_1[], gText_FollowerMon_UteyaVillage_Cautious_2[], gText_FollowerMon_UteyaVillage_Cautious_3[];
extern const u8 gText_FollowerMon_UteyaVillage_Sweet_1[], gText_FollowerMon_UteyaVillage_Sweet_2[], gText_FollowerMon_UteyaVillage_Sweet_3[];
extern const u8 gText_FollowerMon_UteyaVillage_Playful_1[], gText_FollowerMon_UteyaVillage_Playful_2[], gText_FollowerMon_UteyaVillage_Playful_3[];
extern const u8 gText_FollowerMon_UteyaVillage_Calm_1[], gText_FollowerMon_UteyaVillage_Calm_2[], gText_FollowerMon_UteyaVillage_Calm_3[];
extern const u8 gText_FollowerMon_UteyaVillage_Mischievous_1[], gText_FollowerMon_UteyaVillage_Mischievous_2[], gText_FollowerMon_UteyaVillage_Mischievous_3[];
extern const u8 gText_FollowerMon_CalicinBay_Brave_1[], gText_FollowerMon_CalicinBay_Brave_2[], gText_FollowerMon_CalicinBay_Brave_3[];
extern const u8 gText_FollowerMon_CalicinBay_Cautious_1[], gText_FollowerMon_CalicinBay_Cautious_2[], gText_FollowerMon_CalicinBay_Cautious_3[];
extern const u8 gText_FollowerMon_CalicinBay_Sweet_1[], gText_FollowerMon_CalicinBay_Sweet_2[], gText_FollowerMon_CalicinBay_Sweet_3[];
extern const u8 gText_FollowerMon_CalicinBay_Playful_1[], gText_FollowerMon_CalicinBay_Playful_2[], gText_FollowerMon_CalicinBay_Playful_3[];
extern const u8 gText_FollowerMon_CalicinBay_Calm_1[], gText_FollowerMon_CalicinBay_Calm_2[], gText_FollowerMon_CalicinBay_Calm_3[];
extern const u8 gText_FollowerMon_CalicinBay_Mischievous_1[], gText_FollowerMon_CalicinBay_Mischievous_2[], gText_FollowerMon_CalicinBay_Mischievous_3[];
extern const u8 gText_FollowerMon_BattleFrontier_Brave_1[], gText_FollowerMon_BattleFrontier_Brave_2[], gText_FollowerMon_BattleFrontier_Brave_3[];
extern const u8 gText_FollowerMon_BattleFrontier_Cautious_1[], gText_FollowerMon_BattleFrontier_Cautious_2[], gText_FollowerMon_BattleFrontier_Cautious_3[];
extern const u8 gText_FollowerMon_BattleFrontier_Sweet_1[], gText_FollowerMon_BattleFrontier_Sweet_2[], gText_FollowerMon_BattleFrontier_Sweet_3[];
extern const u8 gText_FollowerMon_BattleFrontier_Playful_1[], gText_FollowerMon_BattleFrontier_Playful_2[], gText_FollowerMon_BattleFrontier_Playful_3[];
extern const u8 gText_FollowerMon_BattleFrontier_Calm_1[], gText_FollowerMon_BattleFrontier_Calm_2[], gText_FollowerMon_BattleFrontier_Calm_3[];
extern const u8 gText_FollowerMon_BattleFrontier_Mischievous_1[], gText_FollowerMon_BattleFrontier_Mischievous_2[], gText_FollowerMon_BattleFrontier_Mischievous_3[];
extern const u8 gText_FollowerMon_VarisiForest_Brave_1[], gText_FollowerMon_VarisiForest_Brave_2[], gText_FollowerMon_VarisiForest_Brave_3[];
extern const u8 gText_FollowerMon_VarisiForest_Cautious_1[], gText_FollowerMon_VarisiForest_Cautious_2[], gText_FollowerMon_VarisiForest_Cautious_3[];
extern const u8 gText_FollowerMon_VarisiForest_Sweet_1[], gText_FollowerMon_VarisiForest_Sweet_2[], gText_FollowerMon_VarisiForest_Sweet_3[];
extern const u8 gText_FollowerMon_VarisiForest_Playful_1[], gText_FollowerMon_VarisiForest_Playful_2[], gText_FollowerMon_VarisiForest_Playful_3[];
extern const u8 gText_FollowerMon_VarisiForest_Calm_1[], gText_FollowerMon_VarisiForest_Calm_2[], gText_FollowerMon_VarisiForest_Calm_3[];
extern const u8 gText_FollowerMon_VarisiForest_Mischievous_1[], gText_FollowerMon_VarisiForest_Mischievous_2[], gText_FollowerMon_VarisiForest_Mischievous_3[];
extern const u8 gText_FollowerMon_RubarrDesert_Brave_1[], gText_FollowerMon_RubarrDesert_Brave_2[], gText_FollowerMon_RubarrDesert_Brave_3[];
extern const u8 gText_FollowerMon_RubarrDesert_Cautious_1[], gText_FollowerMon_RubarrDesert_Cautious_2[], gText_FollowerMon_RubarrDesert_Cautious_3[];
extern const u8 gText_FollowerMon_RubarrDesert_Sweet_1[], gText_FollowerMon_RubarrDesert_Sweet_2[], gText_FollowerMon_RubarrDesert_Sweet_3[];
extern const u8 gText_FollowerMon_RubarrDesert_Playful_1[], gText_FollowerMon_RubarrDesert_Playful_2[], gText_FollowerMon_RubarrDesert_Playful_3[];
extern const u8 gText_FollowerMon_RubarrDesert_Calm_1[], gText_FollowerMon_RubarrDesert_Calm_2[], gText_FollowerMon_RubarrDesert_Calm_3[];
extern const u8 gText_FollowerMon_RubarrDesert_Mischievous_1[], gText_FollowerMon_RubarrDesert_Mischievous_2[], gText_FollowerMon_RubarrDesert_Mischievous_3[];
extern const u8 gText_FollowerMon_TormaCave_Brave_1[], gText_FollowerMon_TormaCave_Brave_2[], gText_FollowerMon_TormaCave_Brave_3[];
extern const u8 gText_FollowerMon_TormaCave_Cautious_1[], gText_FollowerMon_TormaCave_Cautious_2[], gText_FollowerMon_TormaCave_Cautious_3[];
extern const u8 gText_FollowerMon_TormaCave_Sweet_1[], gText_FollowerMon_TormaCave_Sweet_2[], gText_FollowerMon_TormaCave_Sweet_3[];
extern const u8 gText_FollowerMon_TormaCave_Playful_1[], gText_FollowerMon_TormaCave_Playful_2[], gText_FollowerMon_TormaCave_Playful_3[];
extern const u8 gText_FollowerMon_TormaCave_Calm_1[], gText_FollowerMon_TormaCave_Calm_2[], gText_FollowerMon_TormaCave_Calm_3[];
extern const u8 gText_FollowerMon_TormaCave_Mischievous_1[], gText_FollowerMon_TormaCave_Mischievous_2[], gText_FollowerMon_TormaCave_Mischievous_3[];
extern const u8 gText_FollowerMon_HeleoRanch_Brave_1[], gText_FollowerMon_HeleoRanch_Brave_2[], gText_FollowerMon_HeleoRanch_Brave_3[];
extern const u8 gText_FollowerMon_HeleoRanch_Cautious_1[], gText_FollowerMon_HeleoRanch_Cautious_2[], gText_FollowerMon_HeleoRanch_Cautious_3[];
extern const u8 gText_FollowerMon_HeleoRanch_Sweet_1[], gText_FollowerMon_HeleoRanch_Sweet_2[], gText_FollowerMon_HeleoRanch_Sweet_3[];
extern const u8 gText_FollowerMon_HeleoRanch_Playful_1[], gText_FollowerMon_HeleoRanch_Playful_2[], gText_FollowerMon_HeleoRanch_Playful_3[];
extern const u8 gText_FollowerMon_HeleoRanch_Calm_1[], gText_FollowerMon_HeleoRanch_Calm_2[], gText_FollowerMon_HeleoRanch_Calm_3[];
extern const u8 gText_FollowerMon_HeleoRanch_Mischievous_1[], gText_FollowerMon_HeleoRanch_Mischievous_2[], gText_FollowerMon_HeleoRanch_Mischievous_3[];
extern const u8 gText_FollowerMon_ForgottenManse_Brave_1[], gText_FollowerMon_ForgottenManse_Brave_2[], gText_FollowerMon_ForgottenManse_Brave_3[];
extern const u8 gText_FollowerMon_ForgottenManse_Cautious_1[], gText_FollowerMon_ForgottenManse_Cautious_2[], gText_FollowerMon_ForgottenManse_Cautious_3[];
extern const u8 gText_FollowerMon_ForgottenManse_Sweet_1[], gText_FollowerMon_ForgottenManse_Sweet_2[], gText_FollowerMon_ForgottenManse_Sweet_3[];
extern const u8 gText_FollowerMon_ForgottenManse_Playful_1[], gText_FollowerMon_ForgottenManse_Playful_2[], gText_FollowerMon_ForgottenManse_Playful_3[];
extern const u8 gText_FollowerMon_ForgottenManse_Calm_1[], gText_FollowerMon_ForgottenManse_Calm_2[], gText_FollowerMon_ForgottenManse_Calm_3[];
extern const u8 gText_FollowerMon_ForgottenManse_Mischievous_1[], gText_FollowerMon_ForgottenManse_Mischievous_2[], gText_FollowerMon_ForgottenManse_Mischievous_3[];
extern const u8 gText_FollowerMon_LakeLaplaz_Brave_1[], gText_FollowerMon_LakeLaplaz_Brave_2[], gText_FollowerMon_LakeLaplaz_Brave_3[];
extern const u8 gText_FollowerMon_LakeLaplaz_Cautious_1[], gText_FollowerMon_LakeLaplaz_Cautious_2[], gText_FollowerMon_LakeLaplaz_Cautious_3[];
extern const u8 gText_FollowerMon_LakeLaplaz_Sweet_1[], gText_FollowerMon_LakeLaplaz_Sweet_2[], gText_FollowerMon_LakeLaplaz_Sweet_3[];
extern const u8 gText_FollowerMon_LakeLaplaz_Playful_1[], gText_FollowerMon_LakeLaplaz_Playful_2[], gText_FollowerMon_LakeLaplaz_Playful_3[];
extern const u8 gText_FollowerMon_LakeLaplaz_Calm_1[], gText_FollowerMon_LakeLaplaz_Calm_2[], gText_FollowerMon_LakeLaplaz_Calm_3[];
extern const u8 gText_FollowerMon_LakeLaplaz_Mischievous_1[], gText_FollowerMon_LakeLaplaz_Mischievous_2[], gText_FollowerMon_LakeLaplaz_Mischievous_3[];
extern const u8 gText_FollowerMon_PeradonForest_Brave_1[], gText_FollowerMon_PeradonForest_Brave_2[], gText_FollowerMon_PeradonForest_Brave_3[];
extern const u8 gText_FollowerMon_PeradonForest_Cautious_1[], gText_FollowerMon_PeradonForest_Cautious_2[], gText_FollowerMon_PeradonForest_Cautious_3[];
extern const u8 gText_FollowerMon_PeradonForest_Sweet_1[], gText_FollowerMon_PeradonForest_Sweet_2[], gText_FollowerMon_PeradonForest_Sweet_3[];
extern const u8 gText_FollowerMon_PeradonForest_Playful_1[], gText_FollowerMon_PeradonForest_Playful_2[], gText_FollowerMon_PeradonForest_Playful_3[];
extern const u8 gText_FollowerMon_PeradonForest_Calm_1[], gText_FollowerMon_PeradonForest_Calm_2[], gText_FollowerMon_PeradonForest_Calm_3[];
extern const u8 gText_FollowerMon_PeradonForest_Mischievous_1[], gText_FollowerMon_PeradonForest_Mischievous_2[], gText_FollowerMon_PeradonForest_Mischievous_3[];
extern const u8 gText_FollowerMon_CarnelidgeVolcano_Brave_1[], gText_FollowerMon_CarnelidgeVolcano_Brave_2[], gText_FollowerMon_CarnelidgeVolcano_Brave_3[];
extern const u8 gText_FollowerMon_CarnelidgeVolcano_Cautious_1[], gText_FollowerMon_CarnelidgeVolcano_Cautious_2[], gText_FollowerMon_CarnelidgeVolcano_Cautious_3[];
extern const u8 gText_FollowerMon_CarnelidgeVolcano_Sweet_1[], gText_FollowerMon_CarnelidgeVolcano_Sweet_2[], gText_FollowerMon_CarnelidgeVolcano_Sweet_3[];
extern const u8 gText_FollowerMon_CarnelidgeVolcano_Playful_1[], gText_FollowerMon_CarnelidgeVolcano_Playful_2[], gText_FollowerMon_CarnelidgeVolcano_Playful_3[];
extern const u8 gText_FollowerMon_CarnelidgeVolcano_Calm_1[], gText_FollowerMon_CarnelidgeVolcano_Calm_2[], gText_FollowerMon_CarnelidgeVolcano_Calm_3[];
extern const u8 gText_FollowerMon_CarnelidgeVolcano_Mischievous_1[], gText_FollowerMon_CarnelidgeVolcano_Mischievous_2[], gText_FollowerMon_CarnelidgeVolcano_Mischievous_3[];
extern const u8 gText_FollowerMon_SeppireCove_Brave_1[], gText_FollowerMon_SeppireCove_Brave_2[], gText_FollowerMon_SeppireCove_Brave_3[];
extern const u8 gText_FollowerMon_SeppireCove_Cautious_1[], gText_FollowerMon_SeppireCove_Cautious_2[], gText_FollowerMon_SeppireCove_Cautious_3[];
extern const u8 gText_FollowerMon_SeppireCove_Sweet_1[], gText_FollowerMon_SeppireCove_Sweet_2[], gText_FollowerMon_SeppireCove_Sweet_3[];
extern const u8 gText_FollowerMon_SeppireCove_Playful_1[], gText_FollowerMon_SeppireCove_Playful_2[], gText_FollowerMon_SeppireCove_Playful_3[];
extern const u8 gText_FollowerMon_SeppireCove_Calm_1[], gText_FollowerMon_SeppireCove_Calm_2[], gText_FollowerMon_SeppireCove_Calm_3[];
extern const u8 gText_FollowerMon_SeppireCove_Mischievous_1[], gText_FollowerMon_SeppireCove_Mischievous_2[], gText_FollowerMon_SeppireCove_Mischievous_3[];
extern const u8 gText_FollowerMon_OrichelleGarden_Brave_1[], gText_FollowerMon_OrichelleGarden_Brave_2[], gText_FollowerMon_OrichelleGarden_Brave_3[];
extern const u8 gText_FollowerMon_OrichelleGarden_Cautious_1[], gText_FollowerMon_OrichelleGarden_Cautious_2[], gText_FollowerMon_OrichelleGarden_Cautious_3[];
extern const u8 gText_FollowerMon_OrichelleGarden_Sweet_1[], gText_FollowerMon_OrichelleGarden_Sweet_2[], gText_FollowerMon_OrichelleGarden_Sweet_3[];
extern const u8 gText_FollowerMon_OrichelleGarden_Playful_1[], gText_FollowerMon_OrichelleGarden_Playful_2[], gText_FollowerMon_OrichelleGarden_Playful_3[];
extern const u8 gText_FollowerMon_OrichelleGarden_Calm_1[], gText_FollowerMon_OrichelleGarden_Calm_2[], gText_FollowerMon_OrichelleGarden_Calm_3[];
extern const u8 gText_FollowerMon_OrichelleGarden_Mischievous_1[], gText_FollowerMon_OrichelleGarden_Mischievous_2[], gText_FollowerMon_OrichelleGarden_Mischievous_3[];
extern const u8 gText_FollowerMon_MimmettJungle_Brave_1[], gText_FollowerMon_MimmettJungle_Brave_2[], gText_FollowerMon_MimmettJungle_Brave_3[];
extern const u8 gText_FollowerMon_MimmettJungle_Cautious_1[], gText_FollowerMon_MimmettJungle_Cautious_2[], gText_FollowerMon_MimmettJungle_Cautious_3[];
extern const u8 gText_FollowerMon_MimmettJungle_Sweet_1[], gText_FollowerMon_MimmettJungle_Sweet_2[], gText_FollowerMon_MimmettJungle_Sweet_3[];
extern const u8 gText_FollowerMon_MimmettJungle_Playful_1[], gText_FollowerMon_MimmettJungle_Playful_2[], gText_FollowerMon_MimmettJungle_Playful_3[];
extern const u8 gText_FollowerMon_MimmettJungle_Calm_1[], gText_FollowerMon_MimmettJungle_Calm_2[], gText_FollowerMon_MimmettJungle_Calm_3[];
extern const u8 gText_FollowerMon_MimmettJungle_Mischievous_1[], gText_FollowerMon_MimmettJungle_Mischievous_2[], gText_FollowerMon_MimmettJungle_Mischievous_3[];
extern const u8 gText_FollowerMon_VictoryRoad_Brave_1[], gText_FollowerMon_VictoryRoad_Brave_2[], gText_FollowerMon_VictoryRoad_Brave_3[];
extern const u8 gText_FollowerMon_VictoryRoad_Cautious_1[], gText_FollowerMon_VictoryRoad_Cautious_2[], gText_FollowerMon_VictoryRoad_Cautious_3[];
extern const u8 gText_FollowerMon_VictoryRoad_Sweet_1[], gText_FollowerMon_VictoryRoad_Sweet_2[], gText_FollowerMon_VictoryRoad_Sweet_3[];
extern const u8 gText_FollowerMon_VictoryRoad_Playful_1[], gText_FollowerMon_VictoryRoad_Playful_2[], gText_FollowerMon_VictoryRoad_Playful_3[];
extern const u8 gText_FollowerMon_VictoryRoad_Calm_1[], gText_FollowerMon_VictoryRoad_Calm_2[], gText_FollowerMon_VictoryRoad_Calm_3[];
extern const u8 gText_FollowerMon_VictoryRoad_Mischievous_1[], gText_FollowerMon_VictoryRoad_Mischievous_2[], gText_FollowerMon_VictoryRoad_Mischievous_3[];
extern const u8 gText_FollowerMon_HessonPass_Brave_1[], gText_FollowerMon_HessonPass_Brave_2[], gText_FollowerMon_HessonPass_Brave_3[];
extern const u8 gText_FollowerMon_HessonPass_Cautious_1[], gText_FollowerMon_HessonPass_Cautious_2[], gText_FollowerMon_HessonPass_Cautious_3[];
extern const u8 gText_FollowerMon_HessonPass_Sweet_1[], gText_FollowerMon_HessonPass_Sweet_2[], gText_FollowerMon_HessonPass_Sweet_3[];
extern const u8 gText_FollowerMon_HessonPass_Playful_1[], gText_FollowerMon_HessonPass_Playful_2[], gText_FollowerMon_HessonPass_Playful_3[];
extern const u8 gText_FollowerMon_HessonPass_Calm_1[], gText_FollowerMon_HessonPass_Calm_2[], gText_FollowerMon_HessonPass_Calm_3[];
extern const u8 gText_FollowerMon_HessonPass_Mischievous_1[], gText_FollowerMon_HessonPass_Mischievous_2[], gText_FollowerMon_HessonPass_Mischievous_3[];
extern const u8 gText_FollowerMon_UteyanRuins_Brave_1[], gText_FollowerMon_UteyanRuins_Brave_2[], gText_FollowerMon_UteyanRuins_Brave_3[];
extern const u8 gText_FollowerMon_UteyanRuins_Cautious_1[], gText_FollowerMon_UteyanRuins_Cautious_2[], gText_FollowerMon_UteyanRuins_Cautious_3[];
extern const u8 gText_FollowerMon_UteyanRuins_Sweet_1[], gText_FollowerMon_UteyanRuins_Sweet_2[], gText_FollowerMon_UteyanRuins_Sweet_3[];
extern const u8 gText_FollowerMon_UteyanRuins_Playful_1[], gText_FollowerMon_UteyanRuins_Playful_2[], gText_FollowerMon_UteyanRuins_Playful_3[];
extern const u8 gText_FollowerMon_UteyanRuins_Calm_1[], gText_FollowerMon_UteyanRuins_Calm_2[], gText_FollowerMon_UteyanRuins_Calm_3[];
extern const u8 gText_FollowerMon_UteyanRuins_Mischievous_1[], gText_FollowerMon_UteyanRuins_Mischievous_2[], gText_FollowerMon_UteyanRuins_Mischievous_3[];
extern const u8 gText_FollowerMon_AscensionTower_Brave_1[], gText_FollowerMon_AscensionTower_Brave_2[], gText_FollowerMon_AscensionTower_Brave_3[];
extern const u8 gText_FollowerMon_AscensionTower_Cautious_1[], gText_FollowerMon_AscensionTower_Cautious_2[], gText_FollowerMon_AscensionTower_Cautious_3[];
extern const u8 gText_FollowerMon_AscensionTower_Sweet_1[], gText_FollowerMon_AscensionTower_Sweet_2[], gText_FollowerMon_AscensionTower_Sweet_3[];
extern const u8 gText_FollowerMon_AscensionTower_Playful_1[], gText_FollowerMon_AscensionTower_Playful_2[], gText_FollowerMon_AscensionTower_Playful_3[];
extern const u8 gText_FollowerMon_AscensionTower_Calm_1[], gText_FollowerMon_AscensionTower_Calm_2[], gText_FollowerMon_AscensionTower_Calm_3[];
extern const u8 gText_FollowerMon_AscensionTower_Mischievous_1[], gText_FollowerMon_AscensionTower_Mischievous_2[], gText_FollowerMon_AscensionTower_Mischievous_3[];
extern const u8 gText_FollowerMon_DaimynFactory_Brave_1[], gText_FollowerMon_DaimynFactory_Brave_2[], gText_FollowerMon_DaimynFactory_Brave_3[];
extern const u8 gText_FollowerMon_DaimynFactory_Cautious_1[], gText_FollowerMon_DaimynFactory_Cautious_2[], gText_FollowerMon_DaimynFactory_Cautious_3[];
extern const u8 gText_FollowerMon_DaimynFactory_Sweet_1[], gText_FollowerMon_DaimynFactory_Sweet_2[], gText_FollowerMon_DaimynFactory_Sweet_3[];
extern const u8 gText_FollowerMon_DaimynFactory_Playful_1[], gText_FollowerMon_DaimynFactory_Playful_2[], gText_FollowerMon_DaimynFactory_Playful_3[];
extern const u8 gText_FollowerMon_DaimynFactory_Calm_1[], gText_FollowerMon_DaimynFactory_Calm_2[], gText_FollowerMon_DaimynFactory_Calm_3[];
extern const u8 gText_FollowerMon_DaimynFactory_Mischievous_1[], gText_FollowerMon_DaimynFactory_Mischievous_2[], gText_FollowerMon_DaimynFactory_Mischievous_3[];
extern const u8 gText_FollowerMon_PlutoHQ_Brave_1[], gText_FollowerMon_PlutoHQ_Brave_2[], gText_FollowerMon_PlutoHQ_Brave_3[];
extern const u8 gText_FollowerMon_PlutoHQ_Cautious_1[], gText_FollowerMon_PlutoHQ_Cautious_2[], gText_FollowerMon_PlutoHQ_Cautious_3[];
extern const u8 gText_FollowerMon_PlutoHQ_Sweet_1[], gText_FollowerMon_PlutoHQ_Sweet_2[], gText_FollowerMon_PlutoHQ_Sweet_3[];
extern const u8 gText_FollowerMon_PlutoHQ_Playful_1[], gText_FollowerMon_PlutoHQ_Playful_2[], gText_FollowerMon_PlutoHQ_Playful_3[];
extern const u8 gText_FollowerMon_PlutoHQ_Calm_1[], gText_FollowerMon_PlutoHQ_Calm_2[], gText_FollowerMon_PlutoHQ_Calm_3[];
extern const u8 gText_FollowerMon_PlutoHQ_Mischievous_1[], gText_FollowerMon_PlutoHQ_Mischievous_2[], gText_FollowerMon_PlutoHQ_Mischievous_3[];
extern const u8 gText_FollowerMon_ScaldingSpa_Brave_1[], gText_FollowerMon_ScaldingSpa_Brave_2[], gText_FollowerMon_ScaldingSpa_Brave_3[];
extern const u8 gText_FollowerMon_ScaldingSpa_Cautious_1[], gText_FollowerMon_ScaldingSpa_Cautious_2[], gText_FollowerMon_ScaldingSpa_Cautious_3[];
extern const u8 gText_FollowerMon_ScaldingSpa_Sweet_1[], gText_FollowerMon_ScaldingSpa_Sweet_2[], gText_FollowerMon_ScaldingSpa_Sweet_3[];
extern const u8 gText_FollowerMon_ScaldingSpa_Playful_1[], gText_FollowerMon_ScaldingSpa_Playful_2[], gText_FollowerMon_ScaldingSpa_Playful_3[];
extern const u8 gText_FollowerMon_ScaldingSpa_Calm_1[], gText_FollowerMon_ScaldingSpa_Calm_2[], gText_FollowerMon_ScaldingSpa_Calm_3[];
extern const u8 gText_FollowerMon_ScaldingSpa_Mischievous_1[], gText_FollowerMon_ScaldingSpa_Mischievous_2[], gText_FollowerMon_ScaldingSpa_Mischievous_3[];
extern const u8 gText_FollowerMon_TreasureBeach_Brave_1[], gText_FollowerMon_TreasureBeach_Brave_2[], gText_FollowerMon_TreasureBeach_Brave_3[];
extern const u8 gText_FollowerMon_TreasureBeach_Cautious_1[], gText_FollowerMon_TreasureBeach_Cautious_2[], gText_FollowerMon_TreasureBeach_Cautious_3[];
extern const u8 gText_FollowerMon_TreasureBeach_Sweet_1[], gText_FollowerMon_TreasureBeach_Sweet_2[], gText_FollowerMon_TreasureBeach_Sweet_3[];
extern const u8 gText_FollowerMon_TreasureBeach_Playful_1[], gText_FollowerMon_TreasureBeach_Playful_2[], gText_FollowerMon_TreasureBeach_Playful_3[];
extern const u8 gText_FollowerMon_TreasureBeach_Calm_1[], gText_FollowerMon_TreasureBeach_Calm_2[], gText_FollowerMon_TreasureBeach_Calm_3[];
extern const u8 gText_FollowerMon_TreasureBeach_Mischievous_1[], gText_FollowerMon_TreasureBeach_Mischievous_2[], gText_FollowerMon_TreasureBeach_Mischievous_3[];
extern const u8 gText_FollowerMon_UltraSpace_Brave_1[], gText_FollowerMon_UltraSpace_Brave_2[], gText_FollowerMon_UltraSpace_Brave_3[];
extern const u8 gText_FollowerMon_UltraSpace_Cautious_1[], gText_FollowerMon_UltraSpace_Cautious_2[], gText_FollowerMon_UltraSpace_Cautious_3[];
extern const u8 gText_FollowerMon_UltraSpace_Sweet_1[], gText_FollowerMon_UltraSpace_Sweet_2[], gText_FollowerMon_UltraSpace_Sweet_3[];
extern const u8 gText_FollowerMon_UltraSpace_Playful_1[], gText_FollowerMon_UltraSpace_Playful_2[], gText_FollowerMon_UltraSpace_Playful_3[];
extern const u8 gText_FollowerMon_UltraSpace_Calm_1[], gText_FollowerMon_UltraSpace_Calm_2[], gText_FollowerMon_UltraSpace_Calm_3[];
extern const u8 gText_FollowerMon_UltraSpace_Mischievous_1[], gText_FollowerMon_UltraSpace_Mischievous_2[], gText_FollowerMon_UltraSpace_Mischievous_3[];
extern const u8 gText_FollowerMon_GrassyRoute_Brave_1[], gText_FollowerMon_GrassyRoute_Brave_2[], gText_FollowerMon_GrassyRoute_Brave_3[];
extern const u8 gText_FollowerMon_GrassyRoute_Cautious_1[], gText_FollowerMon_GrassyRoute_Cautious_2[], gText_FollowerMon_GrassyRoute_Cautious_3[];
extern const u8 gText_FollowerMon_GrassyRoute_Sweet_1[], gText_FollowerMon_GrassyRoute_Sweet_2[], gText_FollowerMon_GrassyRoute_Sweet_3[];
extern const u8 gText_FollowerMon_GrassyRoute_Playful_1[], gText_FollowerMon_GrassyRoute_Playful_2[], gText_FollowerMon_GrassyRoute_Playful_3[];
extern const u8 gText_FollowerMon_GrassyRoute_Calm_1[], gText_FollowerMon_GrassyRoute_Calm_2[], gText_FollowerMon_GrassyRoute_Calm_3[];
extern const u8 gText_FollowerMon_GrassyRoute_Mischievous_1[], gText_FollowerMon_GrassyRoute_Mischievous_2[], gText_FollowerMon_GrassyRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_CliffyRoute_Brave_1[], gText_FollowerMon_CliffyRoute_Brave_2[], gText_FollowerMon_CliffyRoute_Brave_3[];
extern const u8 gText_FollowerMon_CliffyRoute_Cautious_1[], gText_FollowerMon_CliffyRoute_Cautious_2[], gText_FollowerMon_CliffyRoute_Cautious_3[];
extern const u8 gText_FollowerMon_CliffyRoute_Sweet_1[], gText_FollowerMon_CliffyRoute_Sweet_2[], gText_FollowerMon_CliffyRoute_Sweet_3[];
extern const u8 gText_FollowerMon_CliffyRoute_Playful_1[], gText_FollowerMon_CliffyRoute_Playful_2[], gText_FollowerMon_CliffyRoute_Playful_3[];
extern const u8 gText_FollowerMon_CliffyRoute_Calm_1[], gText_FollowerMon_CliffyRoute_Calm_2[], gText_FollowerMon_CliffyRoute_Calm_3[];
extern const u8 gText_FollowerMon_CliffyRoute_Mischievous_1[], gText_FollowerMon_CliffyRoute_Mischievous_2[], gText_FollowerMon_CliffyRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_RiverRoute_Brave_1[], gText_FollowerMon_RiverRoute_Brave_2[], gText_FollowerMon_RiverRoute_Brave_3[];
extern const u8 gText_FollowerMon_RiverRoute_Cautious_1[], gText_FollowerMon_RiverRoute_Cautious_2[], gText_FollowerMon_RiverRoute_Cautious_3[];
extern const u8 gText_FollowerMon_RiverRoute_Sweet_1[], gText_FollowerMon_RiverRoute_Sweet_2[], gText_FollowerMon_RiverRoute_Sweet_3[];
extern const u8 gText_FollowerMon_RiverRoute_Playful_1[], gText_FollowerMon_RiverRoute_Playful_2[], gText_FollowerMon_RiverRoute_Playful_3[];
extern const u8 gText_FollowerMon_RiverRoute_Calm_1[], gText_FollowerMon_RiverRoute_Calm_2[], gText_FollowerMon_RiverRoute_Calm_3[];
extern const u8 gText_FollowerMon_RiverRoute_Mischievous_1[], gText_FollowerMon_RiverRoute_Mischievous_2[], gText_FollowerMon_RiverRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_MountainRoute_Brave_1[], gText_FollowerMon_MountainRoute_Brave_2[], gText_FollowerMon_MountainRoute_Brave_3[];
extern const u8 gText_FollowerMon_MountainRoute_Cautious_1[], gText_FollowerMon_MountainRoute_Cautious_2[], gText_FollowerMon_MountainRoute_Cautious_3[];
extern const u8 gText_FollowerMon_MountainRoute_Sweet_1[], gText_FollowerMon_MountainRoute_Sweet_2[], gText_FollowerMon_MountainRoute_Sweet_3[];
extern const u8 gText_FollowerMon_MountainRoute_Playful_1[], gText_FollowerMon_MountainRoute_Playful_2[], gText_FollowerMon_MountainRoute_Playful_3[];
extern const u8 gText_FollowerMon_MountainRoute_Calm_1[], gText_FollowerMon_MountainRoute_Calm_2[], gText_FollowerMon_MountainRoute_Calm_3[];
extern const u8 gText_FollowerMon_MountainRoute_Mischievous_1[], gText_FollowerMon_MountainRoute_Mischievous_2[], gText_FollowerMon_MountainRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_BeachRoute_Brave_1[], gText_FollowerMon_BeachRoute_Brave_2[], gText_FollowerMon_BeachRoute_Brave_3[];
extern const u8 gText_FollowerMon_BeachRoute_Cautious_1[], gText_FollowerMon_BeachRoute_Cautious_2[], gText_FollowerMon_BeachRoute_Cautious_3[];
extern const u8 gText_FollowerMon_BeachRoute_Sweet_1[], gText_FollowerMon_BeachRoute_Sweet_2[], gText_FollowerMon_BeachRoute_Sweet_3[];
extern const u8 gText_FollowerMon_BeachRoute_Playful_1[], gText_FollowerMon_BeachRoute_Playful_2[], gText_FollowerMon_BeachRoute_Playful_3[];
extern const u8 gText_FollowerMon_BeachRoute_Calm_1[], gText_FollowerMon_BeachRoute_Calm_2[], gText_FollowerMon_BeachRoute_Calm_3[];
extern const u8 gText_FollowerMon_BeachRoute_Mischievous_1[], gText_FollowerMon_BeachRoute_Mischievous_2[], gText_FollowerMon_BeachRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_OceanRoute_Brave_1[], gText_FollowerMon_OceanRoute_Brave_2[], gText_FollowerMon_OceanRoute_Brave_3[];
extern const u8 gText_FollowerMon_OceanRoute_Cautious_1[], gText_FollowerMon_OceanRoute_Cautious_2[], gText_FollowerMon_OceanRoute_Cautious_3[];
extern const u8 gText_FollowerMon_OceanRoute_Sweet_1[], gText_FollowerMon_OceanRoute_Sweet_2[], gText_FollowerMon_OceanRoute_Sweet_3[];
extern const u8 gText_FollowerMon_OceanRoute_Playful_1[], gText_FollowerMon_OceanRoute_Playful_2[], gText_FollowerMon_OceanRoute_Playful_3[];
extern const u8 gText_FollowerMon_OceanRoute_Calm_1[], gText_FollowerMon_OceanRoute_Calm_2[], gText_FollowerMon_OceanRoute_Calm_3[];
extern const u8 gText_FollowerMon_OceanRoute_Mischievous_1[], gText_FollowerMon_OceanRoute_Mischievous_2[], gText_FollowerMon_OceanRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_MarshRoute_Brave_1[], gText_FollowerMon_MarshRoute_Brave_2[], gText_FollowerMon_MarshRoute_Brave_3[];
extern const u8 gText_FollowerMon_MarshRoute_Cautious_1[], gText_FollowerMon_MarshRoute_Cautious_2[], gText_FollowerMon_MarshRoute_Cautious_3[];
extern const u8 gText_FollowerMon_MarshRoute_Sweet_1[], gText_FollowerMon_MarshRoute_Sweet_2[], gText_FollowerMon_MarshRoute_Sweet_3[];
extern const u8 gText_FollowerMon_MarshRoute_Playful_1[], gText_FollowerMon_MarshRoute_Playful_2[], gText_FollowerMon_MarshRoute_Playful_3[];
extern const u8 gText_FollowerMon_MarshRoute_Calm_1[], gText_FollowerMon_MarshRoute_Calm_2[], gText_FollowerMon_MarshRoute_Calm_3[];
extern const u8 gText_FollowerMon_MarshRoute_Mischievous_1[], gText_FollowerMon_MarshRoute_Mischievous_2[], gText_FollowerMon_MarshRoute_Mischievous_3[];
extern const u8 gText_FollowerMon_SnowyRoute_Brave_1[], gText_FollowerMon_SnowyRoute_Brave_2[], gText_FollowerMon_SnowyRoute_Brave_3[];
extern const u8 gText_FollowerMon_SnowyRoute_Cautious_1[], gText_FollowerMon_SnowyRoute_Cautious_2[], gText_FollowerMon_SnowyRoute_Cautious_3[];
extern const u8 gText_FollowerMon_SnowyRoute_Sweet_1[], gText_FollowerMon_SnowyRoute_Sweet_2[], gText_FollowerMon_SnowyRoute_Sweet_3[];
extern const u8 gText_FollowerMon_SnowyRoute_Playful_1[], gText_FollowerMon_SnowyRoute_Playful_2[], gText_FollowerMon_SnowyRoute_Playful_3[];
extern const u8 gText_FollowerMon_SnowyRoute_Calm_1[], gText_FollowerMon_SnowyRoute_Calm_2[], gText_FollowerMon_SnowyRoute_Calm_3[];
extern const u8 gText_FollowerMon_SnowyRoute_Mischievous_1[], gText_FollowerMon_SnowyRoute_Mischievous_2[], gText_FollowerMon_SnowyRoute_Mischievous_3[];

static const struct FollowerLinePool sLinePools[NUM_LINE_THEMES][NUM_PERSONALITIES] =
{
	[THEME_GENERIC] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_Generic_Brave_1, gText_FollowerMon_Generic_Brave_2, gText_FollowerMon_Generic_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_Generic_Cautious_1, gText_FollowerMon_Generic_Cautious_2, gText_FollowerMon_Generic_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_Generic_Sweet_1, gText_FollowerMon_Generic_Sweet_2, gText_FollowerMon_Generic_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_Generic_Playful_1, gText_FollowerMon_Generic_Playful_2, gText_FollowerMon_Generic_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_Generic_Calm_1, gText_FollowerMon_Generic_Calm_2, gText_FollowerMon_Generic_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_Generic_Mischievous_1, gText_FollowerMon_Generic_Mischievous_2, gText_FollowerMon_Generic_Mischievous_3),
	},
	[THEME_ANTHRA_TOWN] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_AnthraTown_Brave_1, gText_FollowerMon_AnthraTown_Brave_2, gText_FollowerMon_AnthraTown_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_AnthraTown_Cautious_1, gText_FollowerMon_AnthraTown_Cautious_2, gText_FollowerMon_AnthraTown_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_AnthraTown_Sweet_1, gText_FollowerMon_AnthraTown_Sweet_2, gText_FollowerMon_AnthraTown_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_AnthraTown_Playful_1, gText_FollowerMon_AnthraTown_Playful_2, gText_FollowerMon_AnthraTown_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_AnthraTown_Calm_1, gText_FollowerMon_AnthraTown_Calm_2, gText_FollowerMon_AnthraTown_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_AnthraTown_Mischievous_1, gText_FollowerMon_AnthraTown_Mischievous_2, gText_FollowerMon_AnthraTown_Mischievous_3),
	},
	[THEME_OLENIC_TOWN] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_OlenicTown_Brave_1, gText_FollowerMon_OlenicTown_Brave_2, gText_FollowerMon_OlenicTown_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_OlenicTown_Cautious_1, gText_FollowerMon_OlenicTown_Cautious_2, gText_FollowerMon_OlenicTown_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_OlenicTown_Sweet_1, gText_FollowerMon_OlenicTown_Sweet_2, gText_FollowerMon_OlenicTown_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_OlenicTown_Playful_1, gText_FollowerMon_OlenicTown_Playful_2, gText_FollowerMon_OlenicTown_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_OlenicTown_Calm_1, gText_FollowerMon_OlenicTown_Calm_2, gText_FollowerMon_OlenicTown_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_OlenicTown_Mischievous_1, gText_FollowerMon_OlenicTown_Mischievous_2, gText_FollowerMon_OlenicTown_Mischievous_3),
	},
	[THEME_RHODANZI_CITY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_RhodanziCity_Brave_1, gText_FollowerMon_RhodanziCity_Brave_2, gText_FollowerMon_RhodanziCity_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_RhodanziCity_Cautious_1, gText_FollowerMon_RhodanziCity_Cautious_2, gText_FollowerMon_RhodanziCity_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_RhodanziCity_Sweet_1, gText_FollowerMon_RhodanziCity_Sweet_2, gText_FollowerMon_RhodanziCity_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_RhodanziCity_Playful_1, gText_FollowerMon_RhodanziCity_Playful_2, gText_FollowerMon_RhodanziCity_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_RhodanziCity_Calm_1, gText_FollowerMon_RhodanziCity_Calm_2, gText_FollowerMon_RhodanziCity_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_RhodanziCity_Mischievous_1, gText_FollowerMon_RhodanziCity_Mischievous_2, gText_FollowerMon_RhodanziCity_Mischievous_3),
	},
	[THEME_FERROX_VILLAGE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_FerroxVillage_Brave_1, gText_FollowerMon_FerroxVillage_Brave_2, gText_FollowerMon_FerroxVillage_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_FerroxVillage_Cautious_1, gText_FollowerMon_FerroxVillage_Cautious_2, gText_FollowerMon_FerroxVillage_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_FerroxVillage_Sweet_1, gText_FollowerMon_FerroxVillage_Sweet_2, gText_FollowerMon_FerroxVillage_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_FerroxVillage_Playful_1, gText_FollowerMon_FerroxVillage_Playful_2, gText_FollowerMon_FerroxVillage_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_FerroxVillage_Calm_1, gText_FollowerMon_FerroxVillage_Calm_2, gText_FollowerMon_FerroxVillage_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_FerroxVillage_Mischievous_1, gText_FollowerMon_FerroxVillage_Mischievous_2, gText_FollowerMon_FerroxVillage_Mischievous_3),
	},
	[THEME_HELEO_CITY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_HeleoCity_Brave_1, gText_FollowerMon_HeleoCity_Brave_2, gText_FollowerMon_HeleoCity_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_HeleoCity_Cautious_1, gText_FollowerMon_HeleoCity_Cautious_2, gText_FollowerMon_HeleoCity_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_HeleoCity_Sweet_1, gText_FollowerMon_HeleoCity_Sweet_2, gText_FollowerMon_HeleoCity_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_HeleoCity_Playful_1, gText_FollowerMon_HeleoCity_Playful_2, gText_FollowerMon_HeleoCity_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_HeleoCity_Calm_1, gText_FollowerMon_HeleoCity_Calm_2, gText_FollowerMon_HeleoCity_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_HeleoCity_Mischievous_1, gText_FollowerMon_HeleoCity_Mischievous_2, gText_FollowerMon_HeleoCity_Mischievous_3),
	},
	[THEME_DAIMYN_CITY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_DaimynCity_Brave_1, gText_FollowerMon_DaimynCity_Brave_2, gText_FollowerMon_DaimynCity_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_DaimynCity_Cautious_1, gText_FollowerMon_DaimynCity_Cautious_2, gText_FollowerMon_DaimynCity_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_DaimynCity_Sweet_1, gText_FollowerMon_DaimynCity_Sweet_2, gText_FollowerMon_DaimynCity_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_DaimynCity_Playful_1, gText_FollowerMon_DaimynCity_Playful_2, gText_FollowerMon_DaimynCity_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_DaimynCity_Calm_1, gText_FollowerMon_DaimynCity_Calm_2, gText_FollowerMon_DaimynCity_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_DaimynCity_Mischievous_1, gText_FollowerMon_DaimynCity_Mischievous_2, gText_FollowerMon_DaimynCity_Mischievous_3),
	},
	[THEME_LAPLAZ_TOWN] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_LaplazTown_Brave_1, gText_FollowerMon_LaplazTown_Brave_2, gText_FollowerMon_LaplazTown_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_LaplazTown_Cautious_1, gText_FollowerMon_LaplazTown_Cautious_2, gText_FollowerMon_LaplazTown_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_LaplazTown_Sweet_1, gText_FollowerMon_LaplazTown_Sweet_2, gText_FollowerMon_LaplazTown_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_LaplazTown_Playful_1, gText_FollowerMon_LaplazTown_Playful_2, gText_FollowerMon_LaplazTown_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_LaplazTown_Calm_1, gText_FollowerMon_LaplazTown_Calm_2, gText_FollowerMon_LaplazTown_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_LaplazTown_Mischievous_1, gText_FollowerMon_LaplazTown_Mischievous_2, gText_FollowerMon_LaplazTown_Mischievous_3),
	},
	[THEME_BRUCCIE_VILLAGE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_BruccieVillage_Brave_1, gText_FollowerMon_BruccieVillage_Brave_2, gText_FollowerMon_BruccieVillage_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_BruccieVillage_Cautious_1, gText_FollowerMon_BruccieVillage_Cautious_2, gText_FollowerMon_BruccieVillage_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_BruccieVillage_Sweet_1, gText_FollowerMon_BruccieVillage_Sweet_2, gText_FollowerMon_BruccieVillage_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_BruccieVillage_Playful_1, gText_FollowerMon_BruccieVillage_Playful_2, gText_FollowerMon_BruccieVillage_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_BruccieVillage_Calm_1, gText_FollowerMon_BruccieVillage_Calm_2, gText_FollowerMon_BruccieVillage_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_BruccieVillage_Mischievous_1, gText_FollowerMon_BruccieVillage_Mischievous_2, gText_FollowerMon_BruccieVillage_Mischievous_3),
	},
	[THEME_EMRALDIN_QUAY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_EmraldinQuay_Brave_1, gText_FollowerMon_EmraldinQuay_Brave_2, gText_FollowerMon_EmraldinQuay_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_EmraldinQuay_Cautious_1, gText_FollowerMon_EmraldinQuay_Cautious_2, gText_FollowerMon_EmraldinQuay_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_EmraldinQuay_Sweet_1, gText_FollowerMon_EmraldinQuay_Sweet_2, gText_FollowerMon_EmraldinQuay_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_EmraldinQuay_Playful_1, gText_FollowerMon_EmraldinQuay_Playful_2, gText_FollowerMon_EmraldinQuay_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_EmraldinQuay_Calm_1, gText_FollowerMon_EmraldinQuay_Calm_2, gText_FollowerMon_EmraldinQuay_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_EmraldinQuay_Mischievous_1, gText_FollowerMon_EmraldinQuay_Mischievous_2, gText_FollowerMon_EmraldinQuay_Mischievous_3),
	},
	[THEME_TSARVOSA_CITY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_TsarvosaCity_Brave_1, gText_FollowerMon_TsarvosaCity_Brave_2, gText_FollowerMon_TsarvosaCity_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_TsarvosaCity_Cautious_1, gText_FollowerMon_TsarvosaCity_Cautious_2, gText_FollowerMon_TsarvosaCity_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_TsarvosaCity_Sweet_1, gText_FollowerMon_TsarvosaCity_Sweet_2, gText_FollowerMon_TsarvosaCity_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_TsarvosaCity_Playful_1, gText_FollowerMon_TsarvosaCity_Playful_2, gText_FollowerMon_TsarvosaCity_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_TsarvosaCity_Calm_1, gText_FollowerMon_TsarvosaCity_Calm_2, gText_FollowerMon_TsarvosaCity_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_TsarvosaCity_Mischievous_1, gText_FollowerMon_TsarvosaCity_Mischievous_2, gText_FollowerMon_TsarvosaCity_Mischievous_3),
	},
	[THEME_UTEYA_VILLAGE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_UteyaVillage_Brave_1, gText_FollowerMon_UteyaVillage_Brave_2, gText_FollowerMon_UteyaVillage_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_UteyaVillage_Cautious_1, gText_FollowerMon_UteyaVillage_Cautious_2, gText_FollowerMon_UteyaVillage_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_UteyaVillage_Sweet_1, gText_FollowerMon_UteyaVillage_Sweet_2, gText_FollowerMon_UteyaVillage_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_UteyaVillage_Playful_1, gText_FollowerMon_UteyaVillage_Playful_2, gText_FollowerMon_UteyaVillage_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_UteyaVillage_Calm_1, gText_FollowerMon_UteyaVillage_Calm_2, gText_FollowerMon_UteyaVillage_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_UteyaVillage_Mischievous_1, gText_FollowerMon_UteyaVillage_Mischievous_2, gText_FollowerMon_UteyaVillage_Mischievous_3),
	},
	[THEME_CALICIN_BAY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_CalicinBay_Brave_1, gText_FollowerMon_CalicinBay_Brave_2, gText_FollowerMon_CalicinBay_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_CalicinBay_Cautious_1, gText_FollowerMon_CalicinBay_Cautious_2, gText_FollowerMon_CalicinBay_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_CalicinBay_Sweet_1, gText_FollowerMon_CalicinBay_Sweet_2, gText_FollowerMon_CalicinBay_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_CalicinBay_Playful_1, gText_FollowerMon_CalicinBay_Playful_2, gText_FollowerMon_CalicinBay_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_CalicinBay_Calm_1, gText_FollowerMon_CalicinBay_Calm_2, gText_FollowerMon_CalicinBay_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_CalicinBay_Mischievous_1, gText_FollowerMon_CalicinBay_Mischievous_2, gText_FollowerMon_CalicinBay_Mischievous_3),
	},
	[THEME_BATTLE_FRONTIER] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_BattleFrontier_Brave_1, gText_FollowerMon_BattleFrontier_Brave_2, gText_FollowerMon_BattleFrontier_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_BattleFrontier_Cautious_1, gText_FollowerMon_BattleFrontier_Cautious_2, gText_FollowerMon_BattleFrontier_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_BattleFrontier_Sweet_1, gText_FollowerMon_BattleFrontier_Sweet_2, gText_FollowerMon_BattleFrontier_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_BattleFrontier_Playful_1, gText_FollowerMon_BattleFrontier_Playful_2, gText_FollowerMon_BattleFrontier_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_BattleFrontier_Calm_1, gText_FollowerMon_BattleFrontier_Calm_2, gText_FollowerMon_BattleFrontier_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_BattleFrontier_Mischievous_1, gText_FollowerMon_BattleFrontier_Mischievous_2, gText_FollowerMon_BattleFrontier_Mischievous_3),
	},
	[THEME_VARISI_FOREST] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_VarisiForest_Brave_1, gText_FollowerMon_VarisiForest_Brave_2, gText_FollowerMon_VarisiForest_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_VarisiForest_Cautious_1, gText_FollowerMon_VarisiForest_Cautious_2, gText_FollowerMon_VarisiForest_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_VarisiForest_Sweet_1, gText_FollowerMon_VarisiForest_Sweet_2, gText_FollowerMon_VarisiForest_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_VarisiForest_Playful_1, gText_FollowerMon_VarisiForest_Playful_2, gText_FollowerMon_VarisiForest_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_VarisiForest_Calm_1, gText_FollowerMon_VarisiForest_Calm_2, gText_FollowerMon_VarisiForest_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_VarisiForest_Mischievous_1, gText_FollowerMon_VarisiForest_Mischievous_2, gText_FollowerMon_VarisiForest_Mischievous_3),
	},
	[THEME_RUBARR_DESERT] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_RubarrDesert_Brave_1, gText_FollowerMon_RubarrDesert_Brave_2, gText_FollowerMon_RubarrDesert_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_RubarrDesert_Cautious_1, gText_FollowerMon_RubarrDesert_Cautious_2, gText_FollowerMon_RubarrDesert_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_RubarrDesert_Sweet_1, gText_FollowerMon_RubarrDesert_Sweet_2, gText_FollowerMon_RubarrDesert_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_RubarrDesert_Playful_1, gText_FollowerMon_RubarrDesert_Playful_2, gText_FollowerMon_RubarrDesert_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_RubarrDesert_Calm_1, gText_FollowerMon_RubarrDesert_Calm_2, gText_FollowerMon_RubarrDesert_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_RubarrDesert_Mischievous_1, gText_FollowerMon_RubarrDesert_Mischievous_2, gText_FollowerMon_RubarrDesert_Mischievous_3),
	},
	[THEME_TORMA_CAVE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_TormaCave_Brave_1, gText_FollowerMon_TormaCave_Brave_2, gText_FollowerMon_TormaCave_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_TormaCave_Cautious_1, gText_FollowerMon_TormaCave_Cautious_2, gText_FollowerMon_TormaCave_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_TormaCave_Sweet_1, gText_FollowerMon_TormaCave_Sweet_2, gText_FollowerMon_TormaCave_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_TormaCave_Playful_1, gText_FollowerMon_TormaCave_Playful_2, gText_FollowerMon_TormaCave_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_TormaCave_Calm_1, gText_FollowerMon_TormaCave_Calm_2, gText_FollowerMon_TormaCave_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_TormaCave_Mischievous_1, gText_FollowerMon_TormaCave_Mischievous_2, gText_FollowerMon_TormaCave_Mischievous_3),
	},
	[THEME_HELEO_RANCH] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_HeleoRanch_Brave_1, gText_FollowerMon_HeleoRanch_Brave_2, gText_FollowerMon_HeleoRanch_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_HeleoRanch_Cautious_1, gText_FollowerMon_HeleoRanch_Cautious_2, gText_FollowerMon_HeleoRanch_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_HeleoRanch_Sweet_1, gText_FollowerMon_HeleoRanch_Sweet_2, gText_FollowerMon_HeleoRanch_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_HeleoRanch_Playful_1, gText_FollowerMon_HeleoRanch_Playful_2, gText_FollowerMon_HeleoRanch_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_HeleoRanch_Calm_1, gText_FollowerMon_HeleoRanch_Calm_2, gText_FollowerMon_HeleoRanch_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_HeleoRanch_Mischievous_1, gText_FollowerMon_HeleoRanch_Mischievous_2, gText_FollowerMon_HeleoRanch_Mischievous_3),
	},
	[THEME_FORGOTTEN_MANSE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_ForgottenManse_Brave_1, gText_FollowerMon_ForgottenManse_Brave_2, gText_FollowerMon_ForgottenManse_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_ForgottenManse_Cautious_1, gText_FollowerMon_ForgottenManse_Cautious_2, gText_FollowerMon_ForgottenManse_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_ForgottenManse_Sweet_1, gText_FollowerMon_ForgottenManse_Sweet_2, gText_FollowerMon_ForgottenManse_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_ForgottenManse_Playful_1, gText_FollowerMon_ForgottenManse_Playful_2, gText_FollowerMon_ForgottenManse_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_ForgottenManse_Calm_1, gText_FollowerMon_ForgottenManse_Calm_2, gText_FollowerMon_ForgottenManse_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_ForgottenManse_Mischievous_1, gText_FollowerMon_ForgottenManse_Mischievous_2, gText_FollowerMon_ForgottenManse_Mischievous_3),
	},
	[THEME_LAKE_LAPLAZ] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_LakeLaplaz_Brave_1, gText_FollowerMon_LakeLaplaz_Brave_2, gText_FollowerMon_LakeLaplaz_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_LakeLaplaz_Cautious_1, gText_FollowerMon_LakeLaplaz_Cautious_2, gText_FollowerMon_LakeLaplaz_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_LakeLaplaz_Sweet_1, gText_FollowerMon_LakeLaplaz_Sweet_2, gText_FollowerMon_LakeLaplaz_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_LakeLaplaz_Playful_1, gText_FollowerMon_LakeLaplaz_Playful_2, gText_FollowerMon_LakeLaplaz_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_LakeLaplaz_Calm_1, gText_FollowerMon_LakeLaplaz_Calm_2, gText_FollowerMon_LakeLaplaz_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_LakeLaplaz_Mischievous_1, gText_FollowerMon_LakeLaplaz_Mischievous_2, gText_FollowerMon_LakeLaplaz_Mischievous_3),
	},
	[THEME_PERADON_FOREST] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_PeradonForest_Brave_1, gText_FollowerMon_PeradonForest_Brave_2, gText_FollowerMon_PeradonForest_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_PeradonForest_Cautious_1, gText_FollowerMon_PeradonForest_Cautious_2, gText_FollowerMon_PeradonForest_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_PeradonForest_Sweet_1, gText_FollowerMon_PeradonForest_Sweet_2, gText_FollowerMon_PeradonForest_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_PeradonForest_Playful_1, gText_FollowerMon_PeradonForest_Playful_2, gText_FollowerMon_PeradonForest_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_PeradonForest_Calm_1, gText_FollowerMon_PeradonForest_Calm_2, gText_FollowerMon_PeradonForest_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_PeradonForest_Mischievous_1, gText_FollowerMon_PeradonForest_Mischievous_2, gText_FollowerMon_PeradonForest_Mischievous_3),
	},
	[THEME_CARNELIDGE_VOLCANO] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_CarnelidgeVolcano_Brave_1, gText_FollowerMon_CarnelidgeVolcano_Brave_2, gText_FollowerMon_CarnelidgeVolcano_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_CarnelidgeVolcano_Cautious_1, gText_FollowerMon_CarnelidgeVolcano_Cautious_2, gText_FollowerMon_CarnelidgeVolcano_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_CarnelidgeVolcano_Sweet_1, gText_FollowerMon_CarnelidgeVolcano_Sweet_2, gText_FollowerMon_CarnelidgeVolcano_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_CarnelidgeVolcano_Playful_1, gText_FollowerMon_CarnelidgeVolcano_Playful_2, gText_FollowerMon_CarnelidgeVolcano_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_CarnelidgeVolcano_Calm_1, gText_FollowerMon_CarnelidgeVolcano_Calm_2, gText_FollowerMon_CarnelidgeVolcano_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_CarnelidgeVolcano_Mischievous_1, gText_FollowerMon_CarnelidgeVolcano_Mischievous_2, gText_FollowerMon_CarnelidgeVolcano_Mischievous_3),
	},
	[THEME_SEPPIRE_COVE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_SeppireCove_Brave_1, gText_FollowerMon_SeppireCove_Brave_2, gText_FollowerMon_SeppireCove_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_SeppireCove_Cautious_1, gText_FollowerMon_SeppireCove_Cautious_2, gText_FollowerMon_SeppireCove_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_SeppireCove_Sweet_1, gText_FollowerMon_SeppireCove_Sweet_2, gText_FollowerMon_SeppireCove_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_SeppireCove_Playful_1, gText_FollowerMon_SeppireCove_Playful_2, gText_FollowerMon_SeppireCove_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_SeppireCove_Calm_1, gText_FollowerMon_SeppireCove_Calm_2, gText_FollowerMon_SeppireCove_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_SeppireCove_Mischievous_1, gText_FollowerMon_SeppireCove_Mischievous_2, gText_FollowerMon_SeppireCove_Mischievous_3),
	},
	[THEME_ORICHELLE_GARDEN] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_OrichelleGarden_Brave_1, gText_FollowerMon_OrichelleGarden_Brave_2, gText_FollowerMon_OrichelleGarden_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_OrichelleGarden_Cautious_1, gText_FollowerMon_OrichelleGarden_Cautious_2, gText_FollowerMon_OrichelleGarden_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_OrichelleGarden_Sweet_1, gText_FollowerMon_OrichelleGarden_Sweet_2, gText_FollowerMon_OrichelleGarden_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_OrichelleGarden_Playful_1, gText_FollowerMon_OrichelleGarden_Playful_2, gText_FollowerMon_OrichelleGarden_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_OrichelleGarden_Calm_1, gText_FollowerMon_OrichelleGarden_Calm_2, gText_FollowerMon_OrichelleGarden_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_OrichelleGarden_Mischievous_1, gText_FollowerMon_OrichelleGarden_Mischievous_2, gText_FollowerMon_OrichelleGarden_Mischievous_3),
	},
	[THEME_MIMMETT_JUNGLE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_MimmettJungle_Brave_1, gText_FollowerMon_MimmettJungle_Brave_2, gText_FollowerMon_MimmettJungle_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_MimmettJungle_Cautious_1, gText_FollowerMon_MimmettJungle_Cautious_2, gText_FollowerMon_MimmettJungle_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_MimmettJungle_Sweet_1, gText_FollowerMon_MimmettJungle_Sweet_2, gText_FollowerMon_MimmettJungle_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_MimmettJungle_Playful_1, gText_FollowerMon_MimmettJungle_Playful_2, gText_FollowerMon_MimmettJungle_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_MimmettJungle_Calm_1, gText_FollowerMon_MimmettJungle_Calm_2, gText_FollowerMon_MimmettJungle_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_MimmettJungle_Mischievous_1, gText_FollowerMon_MimmettJungle_Mischievous_2, gText_FollowerMon_MimmettJungle_Mischievous_3),
	},
	[THEME_VICTORY_ROAD] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_VictoryRoad_Brave_1, gText_FollowerMon_VictoryRoad_Brave_2, gText_FollowerMon_VictoryRoad_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_VictoryRoad_Cautious_1, gText_FollowerMon_VictoryRoad_Cautious_2, gText_FollowerMon_VictoryRoad_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_VictoryRoad_Sweet_1, gText_FollowerMon_VictoryRoad_Sweet_2, gText_FollowerMon_VictoryRoad_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_VictoryRoad_Playful_1, gText_FollowerMon_VictoryRoad_Playful_2, gText_FollowerMon_VictoryRoad_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_VictoryRoad_Calm_1, gText_FollowerMon_VictoryRoad_Calm_2, gText_FollowerMon_VictoryRoad_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_VictoryRoad_Mischievous_1, gText_FollowerMon_VictoryRoad_Mischievous_2, gText_FollowerMon_VictoryRoad_Mischievous_3),
	},
	[THEME_HESSON_PASS] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_HessonPass_Brave_1, gText_FollowerMon_HessonPass_Brave_2, gText_FollowerMon_HessonPass_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_HessonPass_Cautious_1, gText_FollowerMon_HessonPass_Cautious_2, gText_FollowerMon_HessonPass_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_HessonPass_Sweet_1, gText_FollowerMon_HessonPass_Sweet_2, gText_FollowerMon_HessonPass_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_HessonPass_Playful_1, gText_FollowerMon_HessonPass_Playful_2, gText_FollowerMon_HessonPass_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_HessonPass_Calm_1, gText_FollowerMon_HessonPass_Calm_2, gText_FollowerMon_HessonPass_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_HessonPass_Mischievous_1, gText_FollowerMon_HessonPass_Mischievous_2, gText_FollowerMon_HessonPass_Mischievous_3),
	},
	[THEME_UTEYAN_RUINS] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_UteyanRuins_Brave_1, gText_FollowerMon_UteyanRuins_Brave_2, gText_FollowerMon_UteyanRuins_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_UteyanRuins_Cautious_1, gText_FollowerMon_UteyanRuins_Cautious_2, gText_FollowerMon_UteyanRuins_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_UteyanRuins_Sweet_1, gText_FollowerMon_UteyanRuins_Sweet_2, gText_FollowerMon_UteyanRuins_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_UteyanRuins_Playful_1, gText_FollowerMon_UteyanRuins_Playful_2, gText_FollowerMon_UteyanRuins_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_UteyanRuins_Calm_1, gText_FollowerMon_UteyanRuins_Calm_2, gText_FollowerMon_UteyanRuins_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_UteyanRuins_Mischievous_1, gText_FollowerMon_UteyanRuins_Mischievous_2, gText_FollowerMon_UteyanRuins_Mischievous_3),
	},
	[THEME_ASCENSION_TOWER] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_AscensionTower_Brave_1, gText_FollowerMon_AscensionTower_Brave_2, gText_FollowerMon_AscensionTower_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_AscensionTower_Cautious_1, gText_FollowerMon_AscensionTower_Cautious_2, gText_FollowerMon_AscensionTower_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_AscensionTower_Sweet_1, gText_FollowerMon_AscensionTower_Sweet_2, gText_FollowerMon_AscensionTower_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_AscensionTower_Playful_1, gText_FollowerMon_AscensionTower_Playful_2, gText_FollowerMon_AscensionTower_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_AscensionTower_Calm_1, gText_FollowerMon_AscensionTower_Calm_2, gText_FollowerMon_AscensionTower_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_AscensionTower_Mischievous_1, gText_FollowerMon_AscensionTower_Mischievous_2, gText_FollowerMon_AscensionTower_Mischievous_3),
	},
	[THEME_DAIMYN_FACTORY] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_DaimynFactory_Brave_1, gText_FollowerMon_DaimynFactory_Brave_2, gText_FollowerMon_DaimynFactory_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_DaimynFactory_Cautious_1, gText_FollowerMon_DaimynFactory_Cautious_2, gText_FollowerMon_DaimynFactory_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_DaimynFactory_Sweet_1, gText_FollowerMon_DaimynFactory_Sweet_2, gText_FollowerMon_DaimynFactory_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_DaimynFactory_Playful_1, gText_FollowerMon_DaimynFactory_Playful_2, gText_FollowerMon_DaimynFactory_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_DaimynFactory_Calm_1, gText_FollowerMon_DaimynFactory_Calm_2, gText_FollowerMon_DaimynFactory_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_DaimynFactory_Mischievous_1, gText_FollowerMon_DaimynFactory_Mischievous_2, gText_FollowerMon_DaimynFactory_Mischievous_3),
	},
	[THEME_PLUTO_HQ] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_PlutoHQ_Brave_1, gText_FollowerMon_PlutoHQ_Brave_2, gText_FollowerMon_PlutoHQ_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_PlutoHQ_Cautious_1, gText_FollowerMon_PlutoHQ_Cautious_2, gText_FollowerMon_PlutoHQ_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_PlutoHQ_Sweet_1, gText_FollowerMon_PlutoHQ_Sweet_2, gText_FollowerMon_PlutoHQ_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_PlutoHQ_Playful_1, gText_FollowerMon_PlutoHQ_Playful_2, gText_FollowerMon_PlutoHQ_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_PlutoHQ_Calm_1, gText_FollowerMon_PlutoHQ_Calm_2, gText_FollowerMon_PlutoHQ_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_PlutoHQ_Mischievous_1, gText_FollowerMon_PlutoHQ_Mischievous_2, gText_FollowerMon_PlutoHQ_Mischievous_3),
	},
	[THEME_SCALDING_SPA] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_ScaldingSpa_Brave_1, gText_FollowerMon_ScaldingSpa_Brave_2, gText_FollowerMon_ScaldingSpa_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_ScaldingSpa_Cautious_1, gText_FollowerMon_ScaldingSpa_Cautious_2, gText_FollowerMon_ScaldingSpa_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_ScaldingSpa_Sweet_1, gText_FollowerMon_ScaldingSpa_Sweet_2, gText_FollowerMon_ScaldingSpa_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_ScaldingSpa_Playful_1, gText_FollowerMon_ScaldingSpa_Playful_2, gText_FollowerMon_ScaldingSpa_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_ScaldingSpa_Calm_1, gText_FollowerMon_ScaldingSpa_Calm_2, gText_FollowerMon_ScaldingSpa_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_ScaldingSpa_Mischievous_1, gText_FollowerMon_ScaldingSpa_Mischievous_2, gText_FollowerMon_ScaldingSpa_Mischievous_3),
	},
	[THEME_TREASURE_BEACH] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_TreasureBeach_Brave_1, gText_FollowerMon_TreasureBeach_Brave_2, gText_FollowerMon_TreasureBeach_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_TreasureBeach_Cautious_1, gText_FollowerMon_TreasureBeach_Cautious_2, gText_FollowerMon_TreasureBeach_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_TreasureBeach_Sweet_1, gText_FollowerMon_TreasureBeach_Sweet_2, gText_FollowerMon_TreasureBeach_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_TreasureBeach_Playful_1, gText_FollowerMon_TreasureBeach_Playful_2, gText_FollowerMon_TreasureBeach_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_TreasureBeach_Calm_1, gText_FollowerMon_TreasureBeach_Calm_2, gText_FollowerMon_TreasureBeach_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_TreasureBeach_Mischievous_1, gText_FollowerMon_TreasureBeach_Mischievous_2, gText_FollowerMon_TreasureBeach_Mischievous_3),
	},
	[THEME_ULTRA_SPACE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_UltraSpace_Brave_1, gText_FollowerMon_UltraSpace_Brave_2, gText_FollowerMon_UltraSpace_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_UltraSpace_Cautious_1, gText_FollowerMon_UltraSpace_Cautious_2, gText_FollowerMon_UltraSpace_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_UltraSpace_Sweet_1, gText_FollowerMon_UltraSpace_Sweet_2, gText_FollowerMon_UltraSpace_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_UltraSpace_Playful_1, gText_FollowerMon_UltraSpace_Playful_2, gText_FollowerMon_UltraSpace_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_UltraSpace_Calm_1, gText_FollowerMon_UltraSpace_Calm_2, gText_FollowerMon_UltraSpace_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_UltraSpace_Mischievous_1, gText_FollowerMon_UltraSpace_Mischievous_2, gText_FollowerMon_UltraSpace_Mischievous_3),
	},
	[THEME_GRASSY_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_GrassyRoute_Brave_1, gText_FollowerMon_GrassyRoute_Brave_2, gText_FollowerMon_GrassyRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_GrassyRoute_Cautious_1, gText_FollowerMon_GrassyRoute_Cautious_2, gText_FollowerMon_GrassyRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_GrassyRoute_Sweet_1, gText_FollowerMon_GrassyRoute_Sweet_2, gText_FollowerMon_GrassyRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_GrassyRoute_Playful_1, gText_FollowerMon_GrassyRoute_Playful_2, gText_FollowerMon_GrassyRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_GrassyRoute_Calm_1, gText_FollowerMon_GrassyRoute_Calm_2, gText_FollowerMon_GrassyRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_GrassyRoute_Mischievous_1, gText_FollowerMon_GrassyRoute_Mischievous_2, gText_FollowerMon_GrassyRoute_Mischievous_3),
	},
	[THEME_CLIFFY_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_CliffyRoute_Brave_1, gText_FollowerMon_CliffyRoute_Brave_2, gText_FollowerMon_CliffyRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_CliffyRoute_Cautious_1, gText_FollowerMon_CliffyRoute_Cautious_2, gText_FollowerMon_CliffyRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_CliffyRoute_Sweet_1, gText_FollowerMon_CliffyRoute_Sweet_2, gText_FollowerMon_CliffyRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_CliffyRoute_Playful_1, gText_FollowerMon_CliffyRoute_Playful_2, gText_FollowerMon_CliffyRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_CliffyRoute_Calm_1, gText_FollowerMon_CliffyRoute_Calm_2, gText_FollowerMon_CliffyRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_CliffyRoute_Mischievous_1, gText_FollowerMon_CliffyRoute_Mischievous_2, gText_FollowerMon_CliffyRoute_Mischievous_3),
	},
	[THEME_RIVER_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_RiverRoute_Brave_1, gText_FollowerMon_RiverRoute_Brave_2, gText_FollowerMon_RiverRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_RiverRoute_Cautious_1, gText_FollowerMon_RiverRoute_Cautious_2, gText_FollowerMon_RiverRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_RiverRoute_Sweet_1, gText_FollowerMon_RiverRoute_Sweet_2, gText_FollowerMon_RiverRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_RiverRoute_Playful_1, gText_FollowerMon_RiverRoute_Playful_2, gText_FollowerMon_RiverRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_RiverRoute_Calm_1, gText_FollowerMon_RiverRoute_Calm_2, gText_FollowerMon_RiverRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_RiverRoute_Mischievous_1, gText_FollowerMon_RiverRoute_Mischievous_2, gText_FollowerMon_RiverRoute_Mischievous_3),
	},
	[THEME_MOUNTAIN_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_MountainRoute_Brave_1, gText_FollowerMon_MountainRoute_Brave_2, gText_FollowerMon_MountainRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_MountainRoute_Cautious_1, gText_FollowerMon_MountainRoute_Cautious_2, gText_FollowerMon_MountainRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_MountainRoute_Sweet_1, gText_FollowerMon_MountainRoute_Sweet_2, gText_FollowerMon_MountainRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_MountainRoute_Playful_1, gText_FollowerMon_MountainRoute_Playful_2, gText_FollowerMon_MountainRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_MountainRoute_Calm_1, gText_FollowerMon_MountainRoute_Calm_2, gText_FollowerMon_MountainRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_MountainRoute_Mischievous_1, gText_FollowerMon_MountainRoute_Mischievous_2, gText_FollowerMon_MountainRoute_Mischievous_3),
	},
	[THEME_BEACH_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_BeachRoute_Brave_1, gText_FollowerMon_BeachRoute_Brave_2, gText_FollowerMon_BeachRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_BeachRoute_Cautious_1, gText_FollowerMon_BeachRoute_Cautious_2, gText_FollowerMon_BeachRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_BeachRoute_Sweet_1, gText_FollowerMon_BeachRoute_Sweet_2, gText_FollowerMon_BeachRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_BeachRoute_Playful_1, gText_FollowerMon_BeachRoute_Playful_2, gText_FollowerMon_BeachRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_BeachRoute_Calm_1, gText_FollowerMon_BeachRoute_Calm_2, gText_FollowerMon_BeachRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_BeachRoute_Mischievous_1, gText_FollowerMon_BeachRoute_Mischievous_2, gText_FollowerMon_BeachRoute_Mischievous_3),
	},
	[THEME_OCEAN_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_OceanRoute_Brave_1, gText_FollowerMon_OceanRoute_Brave_2, gText_FollowerMon_OceanRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_OceanRoute_Cautious_1, gText_FollowerMon_OceanRoute_Cautious_2, gText_FollowerMon_OceanRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_OceanRoute_Sweet_1, gText_FollowerMon_OceanRoute_Sweet_2, gText_FollowerMon_OceanRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_OceanRoute_Playful_1, gText_FollowerMon_OceanRoute_Playful_2, gText_FollowerMon_OceanRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_OceanRoute_Calm_1, gText_FollowerMon_OceanRoute_Calm_2, gText_FollowerMon_OceanRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_OceanRoute_Mischievous_1, gText_FollowerMon_OceanRoute_Mischievous_2, gText_FollowerMon_OceanRoute_Mischievous_3),
	},
	[THEME_MARSH_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_MarshRoute_Brave_1, gText_FollowerMon_MarshRoute_Brave_2, gText_FollowerMon_MarshRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_MarshRoute_Cautious_1, gText_FollowerMon_MarshRoute_Cautious_2, gText_FollowerMon_MarshRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_MarshRoute_Sweet_1, gText_FollowerMon_MarshRoute_Sweet_2, gText_FollowerMon_MarshRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_MarshRoute_Playful_1, gText_FollowerMon_MarshRoute_Playful_2, gText_FollowerMon_MarshRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_MarshRoute_Calm_1, gText_FollowerMon_MarshRoute_Calm_2, gText_FollowerMon_MarshRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_MarshRoute_Mischievous_1, gText_FollowerMon_MarshRoute_Mischievous_2, gText_FollowerMon_MarshRoute_Mischievous_3),
	},
	[THEME_SNOWY_ROUTE] =
	{
		[PERSONALITY_BRAVE] = LINES(gText_FollowerMon_SnowyRoute_Brave_1, gText_FollowerMon_SnowyRoute_Brave_2, gText_FollowerMon_SnowyRoute_Brave_3),
		[PERSONALITY_CAUTIOUS] = LINES(gText_FollowerMon_SnowyRoute_Cautious_1, gText_FollowerMon_SnowyRoute_Cautious_2, gText_FollowerMon_SnowyRoute_Cautious_3),
		[PERSONALITY_SWEET] = LINES(gText_FollowerMon_SnowyRoute_Sweet_1, gText_FollowerMon_SnowyRoute_Sweet_2, gText_FollowerMon_SnowyRoute_Sweet_3),
		[PERSONALITY_PLAYFUL] = LINES(gText_FollowerMon_SnowyRoute_Playful_1, gText_FollowerMon_SnowyRoute_Playful_2, gText_FollowerMon_SnowyRoute_Playful_3),
		[PERSONALITY_CALM] = LINES(gText_FollowerMon_SnowyRoute_Calm_1, gText_FollowerMon_SnowyRoute_Calm_2, gText_FollowerMon_SnowyRoute_Calm_3),
		[PERSONALITY_MISCHIEVOUS] = LINES(gText_FollowerMon_SnowyRoute_Mischievous_1, gText_FollowerMon_SnowyRoute_Mischievous_2, gText_FollowerMon_SnowyRoute_Mischievous_3),
	},
};

static const u8* GetFollowerMonLine(u8 nature, u8 mapSec, u16 rand)
{
	u8 personality = (nature < NUM_NATURES) ? sNaturePersonalities[nature] : 0;
	u8 theme = (mapSec <= MAPSEC_NONE) ? sMapSecThemes[mapSec] : THEME_GENERIC;
	const struct FollowerLinePool* pool = &sLinePools[theme][personality];

	if (pool->count == 0)
		pool = &sLinePools[THEME_GENERIC][personality];

	return pool->lines[rand % pool->count];
}

// Leaves the follower's line in gLoadPointer for the talk script's callstd
void FollowerMon_PickLine(void)
{
	struct Pokemon* mon = GetFollowerMon();
	u8 nature = (mon != NULL) ? GetNature(mon) : 0;

	gLoadPointer = GetFollowerMonLine(nature, GetCurrentRegionMapSectionId(), Random());
}

bool8 ShouldFollowerMonSlideIntoBattle(u8 battler)
{
	struct Pokemon* mon;

	if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_SAFARI | BATTLE_TYPE_OLD_MAN | BATTLE_TYPE_POKE_DUDE))
		return FALSE;

	if (GetBattlerPosition(battler) != B_POSITION_PLAYER_LEFT)
		return FALSE;

	if (!IsMonFollowerActive() || gEventObjects[gFollowerState.objId].invisible)
		return FALSE; //Not out of its ball, so it comes out of one

	//Rental and partner teams replace the party, so make sure this is the Pokemon that was following
	mon = &gPlayerParty[gBattlerPartyIndexes[battler]];
	return mon == GetFollowerMon() && GetMonData(mon, MON_DATA_SPECIES, NULL) == sShownSpecies;
}

//DoPokeballSendOutAnimation (0x804A938) doesn't create the ball sprite. It queues this task, which creates
//and throws the ball a frame later, and it returns 0 rather than a sprite id
#define Task_DoPokeballSendOutAnim ((TaskFunc) (0x0804A9A0 | 1))
#define tSendOutBattler data[3]

static void CancelPokeballSendOut(u8 battler)
{
	for (u32 i = 0; i < NUM_TASKS; ++i)
	{
		if (gTasks[i].isActive && gTasks[i].func == Task_DoPokeballSendOutAnim && gTasks[i].tSendOutBattler == battler)
		{
			DestroyTask(i);
			return;
		}
	}
}

//The intro's player trainer sprite carries this in data[6]/[7] as its slide-out follow-up. That follow-up is
//what loads the Pokemon's graphics (0x80335F8 frees the trainer, then calls BattleLoadPlayerMonSpriteGfx), and
//the send out starts ~19 frames before it runs; a ball covers that gap, a slide can't
#define SpriteCB_FreePlayerSpriteLoadMonSprite (0x080335F8 | 1)
#define sTrainerBattler data[5]
#define sTrainerSlideFramesLeft data[0] //AnimTranslateLinear's countdown; the follow-up runs once it hits 0

static struct Sprite* FindPlayerTrainerSlidingOut(u8 battler)
{
	for (u32 i = 0; i < MAX_SPRITES; ++i)
	{
		struct Sprite* sprite = &gSprites[i];

		if (sprite->inUse && sprite->sTrainerBattler == battler
		&& (u16) sprite->data[6] == (SpriteCB_FreePlayerSpriteLoadMonSprite & 0xFFFF)
		&& (u16) sprite->data[7] == (SpriteCB_FreePlayerSpriteLoadMonSprite >> 16))
			return sprite;
	}

	return NULL;
}

//The trainer's frames come out of the same decompression buffer as the Pokemon's, copied each time its throw
//animation advances, so the Pokemon's graphics can only go in early once the trainer will be destroyed before
//its next frame. That's ~18 frames into its 50 frame slide for every back pic (last change before 50 is at 32/33)
static bool8 TryLoadFollowerMonGfxEarly(u8 battler)
{
	struct Sprite* trainer = FindPlayerTrainerSlidingOut(battler);

	if (trainer == NULL)
		return TRUE; //Its follow-up has already loaded them

	if (!trainer->animEnded && !trainer->animPaused && trainer->sTrainerSlideFramesLeft >= trainer->animDelayCounter)
		return FALSE;

	BattleLoadPlayerMonSpriteGfx(GetBankPartyData(battler), battler);
	StartSpriteAnim(&gSprites[gBattlerSpriteIds[battler]], 0); //Copies the new frame in, as the follow-up does
	return TRUE;
}

//Takes over from the vanilla send out once it has created the Pokemon's sprite and queued the Poke Ball.
//The throw is cancelled and the Pokemon runs in from the left; ballAnimActive stays set until it arrives so
//the healthbox and shiny sparkles wait for it the same way they wait for the ball
void StartFollowerMonBattleSlideIn(u8 battler)
{
	struct Sprite* control = &gSprites[gBattleControllerData[battler]];
	struct Sprite* mon = &gSprites[gBattlerSpriteIds[battler]];

	CancelPokeballSendOut(battler);
	control->callback = SpriteCallbackDummy; //Otherwise it takes over the Pokemon's callback once it's visible

	mon->pos2.x = -(mon->pos1.x + 32); //Fully off the left edge
	mon->callback = SpriteCB_FollowerMonWaitForGfx; //Stays invisible until its graphics are loaded
}

//These two callbacks must not be static. GCC 7.1's -fipa-pta drops every store through the sprite pointer of a
//static callback whose address is only ever written into gSprites, which once left the slide running forever
void SpriteCB_FollowerMonWaitForGfx(struct Sprite* sprite)
{
	if (!TryLoadFollowerMonGfxEarly(sprite->data[0]))
		return;

	sprite->invisible = FALSE;
	sprite->callback = SpriteCB_FollowerMonSlideIn;
}

void SpriteCB_FollowerMonSlideIn(struct Sprite* sprite)
{
	u8 battler = sprite->data[0];

	sprite->pos2.x += BATTLE_SLIDE_SPEED;
	if (sprite->pos2.x < 0)
		return;

	sprite->pos2.x = 0;
	PlayCry1(sprite->data[2], -25);
	gBattleSpritesDataPtr->healthBoxesData[battler].ballAnimActive = FALSE;
	gDoingBattleAnim = FALSE;
	sprite->callback = SpriteCallbackDummy;
}
