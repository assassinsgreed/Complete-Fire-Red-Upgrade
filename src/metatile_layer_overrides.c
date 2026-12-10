#include "defines.h"
#include "../include/event_object_movement.h"
#include "../include/fieldmap.h"
#include "../include/main.h"
#include "../include/sprite.h"
#include "../include/constants/maps.h"
#include "../include/new/follow_me.h"
#include "../include/new/follower_mon.h"

/*
Route 8 layer type overrides, for tiles whose shared metatile attributes can't be edited but that
must draw differently under Route 8's fog. Nothing for those runs on any other map. The same per-frame
OAM pass also keeps large Pokemon followers in front of top-layer tiles behind them, on every map.

NORMAL puts the top layer on BG1 (priority 1), above the overworld fog sprites
(OAM priority 2). COVERED moves it to BG2, where the fog draws over it, but a
priority-2 sprite would then draw over it too. BuildOamBufferWithOcclusion puts the
overlapping parts of those sprites back underneath, so overridden COVERED tiles
still hide sprites the way they did as NORMAL.

The overrides are positions, not metatile ids, so the checks are coordinate compares: per tile
for every metatile drawn while walking, and per screen rectangle for the sprites every frame.
Going through the map grid for them made walking visibly slow.
*/

#define METATILE_ATTRIBUTE_LAYER_TYPE 6 // Attribute bits 28-30

// Not vanilla's numbering: the base ROM's triple-layer DrawMetatile (jump table @0x885058C)
// renumbers layer types as 0/1 normal, 2 covered, 3 triple, 4 split.
#define METATILE_LAYER_TYPE_NORMAL_MAX 1
#define METATILE_LAYER_TYPE_COVERED    2
#define METATILE_LAYER_TYPE_SPLIT      4 // Bottom on BG3, top on BG1, BG2 empty
#define NO_LAYER_OVERRIDE              0xFF
#define MAP_OFFSET                     7

struct MetatileLayerOverride
{
	u8 x, y, width, height;
	u8 layerType;
};

typedef u16 __attribute__((may_alias)) AliasedU16;
#define MAX_SPAN_TILES    3  // A sprite up to 32px wide or tall touches at most 3 tiles

// An override in screen pixels, for the per-frame sprite work
struct ScreenRect
{
	s16 left, top, right, bottom; // right and bottom exclusive
};

// Map coordinates. The tree crown and window rows are where metatiles 0FA/0FB/04F sit on Route 8;
// moving those metatiles in the map editor means updating these.
static const struct MetatileLayerOverride sRoute8LayerOverrides[] =
{
	{27,  94, 3, 11, METATILE_LAYER_TYPE_COVERED}, // Bridge planks
	// The white corner pillar above the doorway (31,158)-(31,159) stays on BG1: the player in the
	// doorway overlaps it, and moving it under the fog would hide the player behind the fog too.
	{32, 159, 1,  2, METATILE_LAYER_TYPE_COVERED}, // Southern building's tan brick column
	{33,  10, 7,  1, METATILE_LAYER_TYPE_COVERED}, // Northern building's window bottom edge (04F)
	{33, 160, 7,  1, METATILE_LAYER_TYPE_COVERED}, // Southern building's window bottom edge (04F)
	{36, 100, 4,  1, METATILE_LAYER_TYPE_COVERED}, // Tree crowns over the ledge (0FA/0FB)
	{34, 101, 2,  1, METATILE_LAYER_TYPE_COVERED},
	{32, 102, 2,  1, METATILE_LAYER_TYPE_COVERED},
	{30, 103, 2,  1, METATILE_LAYER_TYPE_COVERED},
	{23, 104, 4,  1, METATILE_LAYER_TYPE_COVERED},
};

static bool8 IsOnRoute8(void)
{
	return gSaveBlock1->location.mapGroup == MAP_GROUP(ROUTE_8)
		&& gSaveBlock1->location.mapNum == MAP_NUM(ROUTE_8);
}

// x/y are map grid coordinates (map coordinates + MAP_OFFSET), as the engine passes them.
// Callers must check IsOnRoute8.
static u8 GetLayerTypeOverride(s16 x, s16 y)
{
	u32 i;
	s32 mapX = x - MAP_OFFSET;
	s32 mapY = y - MAP_OFFSET;

	for (i = 0; i < ARRAY_COUNT(sRoute8LayerOverrides); ++i)
	{
		const struct MetatileLayerOverride* override = &sRoute8LayerOverrides[i];

		if (mapY >= override->y && mapY < override->y + override->height
		&& mapX >= override->x && mapX < override->x + override->width)
			return override->layerType;
	}

	return NO_LAYER_OVERRIDE;
}

// Callers must check IsOnRoute8.
static bool8 DoesRegionHaveLayerOverride(s32 left, s32 top, s32 width, s32 height)
{
	u32 i;
	s32 mapLeft = left - MAP_OFFSET;
	s32 mapTop = top - MAP_OFFSET;

	for (i = 0; i < ARRAY_COUNT(sRoute8LayerOverrides); ++i)
	{
		const struct MetatileLayerOverride* override = &sRoute8LayerOverrides[i];

		if (mapTop < override->y + override->height && mapTop + height > override->y
		&& mapLeft < override->x + override->width && mapLeft + width > override->x)
			return TRUE;
	}

	return FALSE;
}

// A NORMAL metatile moved to COVERED: its top layer hid sprites from BG1 and must keep doing so.
// One that was already COVERED never hid sprites, e.g. a doorway the player stands in.
static bool8 IsSpriteOccluderAt(s16 x, s16 y)
{
	return GetLayerTypeOverride(x, y) == METATILE_LAYER_TYPE_COVERED
		&& MapGridGetMetatileField(x, y, METATILE_ATTRIBUTE_LAYER_TYPE) <= METATILE_LAYER_TYPE_NORMAL_MAX;
}

static bool8 IsNextToSpriteOccluder(s16 x, s16 y)
{
	s32 dx, dy;

	for (dy = -1; dy <= 1; ++dy)
	{
		for (dx = -1; dx <= 1; ++dx)
		{
			if ((dx != 0 || dy != 0) && IsSpriteOccluderAt(x + dx, y + dy))
				return TRUE;
		}
	}

	return FALSE;
}

u8 MapGridGetMetatileLayerTypeAt(s16 x, s16 y)
{
	u8 layerType;

	if (!IsOnRoute8() || !DoesRegionHaveLayerOverride(x - 1, y - 1, 3, 3)) // This tile and its neighbours
		return MapGridGetMetatileField(x, y, METATILE_ATTRIBUTE_LAYER_TYPE);

	layerType = GetLayerTypeOverride(x, y);

	if (layerType != NO_LAYER_OVERRIDE)
		return layerType;

	layerType = MapGridGetMetatileField(x, y, METATILE_ATTRIBUTE_LAYER_TYPE);

	// A sprite piece pushed under an occluder can stick out up to 7px onto its neighbours.
	// SPLIT draws exactly like NORMAL for everything at priority 2 and above, but keeps the
	// bottom layer off BG2 so that overhang isn't cut off by it.
	if (layerType <= METATILE_LAYER_TYPE_NORMAL_MAX && IsNextToSpriteOccluder(x, y))
		return METATILE_LAYER_TYPE_SPLIT;

	return layerType;
}

/*
Sprites under overridden COVERED tiles (Route 8 bridge, tree crowns 0FA/0FB, ...).

Those top layers have to be under the fog but over a sprite such as a surfer or its surf
blob. The fog is a priority-2 sprite, the surfer is a priority-2 sprite drawn in front of
it, and no BG layer can sit between two sprites of the same priority. So every frame each
priority-2 sprite overlapping an occluder tile is split into 8x8 pieces:
- Pieces clear of occluder tiles stay in the sprite at priority 2, in front of the fog as usual.
- A copy of the whole sprite is appended after every other OAM entry at priority 3, under
  BG2. Where the priority-2 pieces exist they win, so only the occluded pieces show.

The copy has to come after the fog in OAM. A priority-3 piece earlier in OAM than the fog
would either punch a hole in the fog or get raised back over BG2, depending on how the
hardware resolves sprite-vs-sprite overlap at different priorities.

Everything is rebuilt from scratch each frame and restored before returning, so there is
no state to clean up on warps, battles or saves.
*/

#define METATILE_LAYER_TYPE_TRIPLE 3
#define NUM_METATILES_IN_PRIMARY   0x280

// Everything that runs per frame reads the map grid straight from RAM. The engine's lookups cost a long call
// each, and on Route 8 MapGridGetMetatileLayerTypeAt above adds a neighbour scan: per sprite, every frame, that
// made walking near the bridge visibly slow.
#define GRID_ID_MASK         0x3FF
#define GRID_COLLISION_MASK  0xC00 // Set on blocks off the map, so they read as solid
#define GRID_ELEVATION_SHIFT 12
#define GRID_UNDEFINED       0x3FF // Vanilla's marker; also used here for blocks off the map

extern struct BackupMapLayout gBackupMapLayout;

static u16 GetGridBlock(s32 x, s32 y)
{
	if (x < 0 || y < 0 || x >= gBackupMapLayout.width || y >= gBackupMapLayout.height)
		return GRID_UNDEFINED | GRID_COLLISION_MASK;

	return gBackupMapLayout.map[x + gBackupMapLayout.width * y];
}

struct TilesetData
{
	const u32* attributes[2]; // Primary, secondary
	const u16* metatiles[2];
};

static void GetTilesetData(struct TilesetData* data)
{
	const struct MapLayout* layout = gMapHeader.mapLayout;

	data->attributes[0] = layout->primaryTileset->metatileAttributes;
	data->attributes[1] = layout->secondaryTileset->metatileAttributes;
	data->metatiles[0] = layout->primaryTileset->metatiles;
	data->metatiles[1] = layout->secondaryTileset->metatiles;
}

/*
Route 8's overrides over a 3x3 square of grid tiles whose top-left is at screen pixel (left, top), as a mask with bit
(ty * 3 + tx) for each tile, built straight from the on-screen rects. Every override tile is NORMAL in the tileset (checked against the ROM for all of them), so
each one hid sprites from BG1 and has to keep hiding them: the rects alone say which tiles occlude, with no map
reads. An override placed on a tile that's already COVERED, like the doorway, would need IsSpriteOccluderAt's
layer check here too.
*/
static u32 GetOverrideMask(s32 left, s32 top, const struct ScreenRect* rects, u32 count)
{
	u32 i, mask = 0;

	for (i = 0; i < count; ++i)
	{
		// The rects and the window are both on the tile grid, so these differences are whole tiles
		s32 x, y;
		s32 x0 = max(rects[i].left - left, 0) >> 4;
		s32 x1 = min(rects[i].right - left, MAX_SPAN_TILES * 16) >> 4;
		s32 y0 = max(rects[i].top - top, 0) >> 4;
		s32 y1 = min(rects[i].bottom - top, MAX_SPAN_TILES * 16) >> 4;

		for (y = y0; y < y1; ++y)
		{
			for (x = x0; x < x1; ++x)
				mask |= 1u << (y * MAX_SPAN_TILES + x);
		}
	}

	return mask;
}

static bool8 HasTopLayer(u16 block, const struct TilesetData* tilesets)
{
	u32 id = block & GRID_ID_MASK;
	u32 secondary = 0;
	const u16* tiles;
	u32 layerType;

	if (id == GRID_UNDEFINED)
		return FALSE;

	if (id >= NUM_METATILES_IN_PRIMARY)
	{
		id -= NUM_METATILES_IN_PRIMARY;
		secondary = 1;
	}

	layerType = (tilesets->attributes[secondary][id] >> 28) & 7;
	if (layerType == METATILE_LAYER_TYPE_COVERED)
		return FALSE;
	if (layerType == METATILE_LAYER_TYPE_TRIPLE) // Its BG1 tiles aren't at the usual offset
		return TRUE;

	tiles = tilesets->metatiles[secondary] + id * 8 + 4; // Bottom layer's 4 tiles, then the top layer's
	return ((tiles[0] | tiles[1] | tiles[2] | tiles[3]) & 0x3FF) != 0; // Tile 0 is blank
}

#define MAX_SPLIT_SPRITES 4  // Player, surf blob, follower, follower's surf blob
#define MAX_SPLIT_PIECES  16 // 32x32 in 8x8 pieces; larger sprites aren't split
#define OCCLUDED_PRIORITY 3
#define MAX_FOLLOWER_PIECES   64 // 64x64 in 8-wide strips, worst case
#define BRIDGE_ELEVATION      15 // Walkable on and under; objects keep their elevation on it
#define MAX_FOLLOWER_SPAN     5  // A 64px sprite off the tile grid touches 5 tiles
#define FOLLOWER_WINDOW_ROW         0x1F      // Bits of one row of the 5x5 window
#define FOLLOWER_WINDOW_LEFT_COLUMN 0x0108421 // Bits of its left column

extern u8 gOamLimit;

struct SplitSprite
{
	struct Sprite* sprite;
	const struct SubspriteTable* subspriteTables;
	u8 subspriteTableNum;
	u8 subspriteMode;
	bool8 appendCopy;
};

struct SplitBuffers
{
	struct SplitSprite saved[MAX_SPLIT_SPRITES];
	struct SubspriteTable tables[MAX_SPLIT_SPRITES][2]; // [0] unused: table 0 means "no subsprites"
	struct Subsprite pieces[MAX_SPLIT_SPRITES][MAX_SPLIT_PIECES];
	struct Subsprite followerPieces[MAX_FOLLOWER_PIECES];
};

// The sprite is drawn as one block at a single priority, or it isn't a split candidate.
static bool8 GetSingleBlockPriority(const struct Sprite* sprite, u8* priority)
{
	if (sprite->subspriteMode != SUBSPRITES_OFF && sprite->subspriteTableNum != 0 && sprite->subspriteTables != NULL)
	{
		const struct SubspriteTable* table = &sprite->subspriteTables[sprite->subspriteTableNum];

		if (table->subsprites != NULL)
		{
			if (table->subspriteCount != 1)
				return FALSE;

			*priority = (sprite->subspriteMode == SUBSPRITES_IGNORE_PRIORITY) ? sprite->oam.priority : table->subsprites[0].priority;
			return TRUE;
		}
	}

	*priority = sprite->oam.priority;
	return TRUE;
}

// Mask of a 3x3 window's tiles in lines first..last (clipped to the window): rows when stride is 3 and step 1,
// columns when stride is 1 and step 3.
static u32 GetSpanTileMask(s32 first, s32 last, u32 stride, u32 step)
{
	u32 line, i, mask = 0;
	u32 lineBits = 0;

	for (i = 0; i < MAX_SPAN_TILES; ++i)
		lineBits |= 1u << (i * step);

	for (line = max(first, 0); (s32) line <= last && line < MAX_SPAN_TILES; ++line)
		mask |= lineBits << (line * stride);

	return mask;
}

// gridOriginX/Y: screen position of grid tile (0,0). Returns how many pieces stay in
// front, or -1 if the sprite touches no occluder.
static s32 SplitSpriteAroundOccluders(const struct Sprite* sprite, const struct ScreenRect* overrideRects, u32 numOverrideRects,
									  s32 gridOriginX, s32 gridOriginY, struct Subsprite* pieces)
{
	u32 row, col, cols, rows;
	s32 centerX, centerY, width, height, firstTileX, firstTileY;
	u32 occluderMask;
	u16 rowTiles[4], colTiles[4]; // Mask bits of the tiles each piece row/column touches
	bool8 hFlip, vFlip, anyOccluded = FALSE;
	s32 count = 0;

	width = gOamDimensions[sprite->oam.shape][sprite->oam.size].width;
	height = gOamDimensions[sprite->oam.shape][sprite->oam.size].height;
	centerX = sprite->pos1.x + sprite->pos2.x;
	centerY = sprite->pos1.y + sprite->pos2.y;

	if (sprite->coordOffsetEnabled)
	{
		centerX += gSpriteCoordOffsetX;
		centerY += gSpriteCoordOffsetY;
	}

	// Arithmetic shifts floor, so this is right left of / above the grid origin too.
	firstTileX = (centerX + sprite->centerToCornerVecX - gridOriginX) >> 4;
	firstTileY = (centerY + sprite->centerToCornerVecY - gridOriginY) >> 4;

	occluderMask = GetOverrideMask(gridOriginX + firstTileX * 16, gridOriginY + firstTileY * 16, overrideRects, numOverrideRects);
	if (occluderMask == 0)
		return -1;

	cols = width / 8;
	rows = height / 8;
	hFlip = (sprite->oam.matrixNum & ST_OAM_HFLIP) != 0;
	vFlip = (sprite->oam.matrixNum & ST_OAM_VFLIP) != 0;

	// Offsets from the centre, flipped the same way AddSubspritesToOamBuffer flips them. A piece is over an
	// occluder when one tile is in both its row's and its column's set.
	for (row = 0; row < rows; ++row)
	{
		s32 pieceY = sprite->centerToCornerVecY + row * 8;
		s32 top = centerY + (vFlip ? -(pieceY + 8) : pieceY) - gridOriginY;

		rowTiles[row] = GetSpanTileMask((top >> 4) - firstTileY, ((top + 7) >> 4) - firstTileY, MAX_SPAN_TILES, 1);
	}

	for (col = 0; col < cols; ++col)
	{
		s32 pieceX = sprite->centerToCornerVecX + col * 8;
		s32 left = centerX + (hFlip ? -(pieceX + 8) : pieceX) - gridOriginX;

		colTiles[col] = GetSpanTileMask((left >> 4) - firstTileX, ((left + 7) >> 4) - firstTileX, 1, MAX_SPAN_TILES);
	}

	for (row = 0; row < rows; ++row)
	{
		for (col = 0; col < cols; ++col)
		{
			if (occluderMask & rowTiles[row] & colTiles[col])
			{
				anyOccluded = TRUE;
				continue;
			}

			pieces[count].x = sprite->centerToCornerVecX + col * 8;
			pieces[count].y = sprite->centerToCornerVecY + row * 8;
			pieces[count].shape = ST_OAM_SQUARE;
			pieces[count].size = 0; // 8x8
			pieces[count].tileOffset = row * cols + col;
			pieces[count].priority = sprite->oam.priority; // Unused under SUBSPRITES_IGNORE_PRIORITY
			++count;
		}
	}

	return anyOccluded ? count : -1;
}

static bool8 IsDummyOamEntry(const struct OamData* oam)
{
	const u16* entry = (const u16*) oam;
	const u16* dummy = (const u16*) &gDummyOamData;

	// The fourth halfword holds affine matrix data, not attributes.
	return entry[0] == dummy[0] && entry[1] == dummy[1] && entry[2] == dummy[2];
}

static void AppendOccludedCopies(const struct SplitBuffers* buffers, u32 numSplit)
{
	u32 i, freeIndex = gOamLimit;

	while (freeIndex > 0 && IsDummyOamEntry(&gMain.oamBuffer[freeIndex - 1]))
		--freeIndex;

	for (i = 0; i < numSplit && freeIndex < gOamLimit; ++i)
	{
		// BuildOamBuffer has just set oam.x/y for this frame.
		const u16* src = (const u16*) &buffers->saved[i].sprite->oam;
		u16* dst = (u16*) &gMain.oamBuffer[freeIndex];

		if (!buffers->saved[i].appendCopy)
			continue;

		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = (src[2] & ~0x0C00) | (OCCLUDED_PRIORITY << 10);
		++freeIndex;
	}
}

/*
Pokemon followers wider or taller than the player (32x32 and 64x64) reach into the tiles beside and above their
own. Top-layer tiles there, such as roofs, are on BG1, above the follower's OAM priority 2, so they cut into it
even though they're behind it. The 16x32 player only ever overlaps its own column, where that's intended.

Each frame the follower is cut into 8px-tall strips, and those over a top-layer tile behind it are raised to
priority 1, which draws over BG1. Top-layer tiles are judged as connected shapes, never one by one, so a building is
wholly in front of the follower or wholly behind it:
- A shape that reaches the follower's own row is in front and keeps covering it: a roof whose walkable top row it
  stands on or beside, a house it walks down the side of, canopy over its tile.
- A shape that stops north of its row is behind it. Below such a shape is a base row, which mappers make COVERED
  so it draws under sprites, so the roof above has to as well. Anthra's eave and Heleo's guardhouse wall are this.
Tiles above its elevation, bridge decks included, always cover it: on the layer above a bridge its elevation already
puts the whole sprite over BG1, so it only gets here when it's on the layer under one, like the player.
A deck's landing is the higher ground the deck runs onto, in the deck's own row. Landings are COVERED (on BG2), so
they can't cover a sprite, but it's under the bridge they carry: the strips over them aren't drawn at all.
Stepping down off a higher layer onto an elevation 0 tile (off a bridge, down stairs), it takes the player's lower
priority (NewEventObjectUpdateSubpriority) so the player in front draws over it, but it still reaches back over the
layer it left: strips over that layer's top tiles (or bridge decks) are raised, as if it were still up there.
Each strip goes by its centre pixel, so mid-step it's at most 4px off where two shapes' verdicts differ.
*/

// Spreads the bits of seed through the touching tiles of shape, until nothing changes.
// Shifting by one moves a tile sideways, so the bits that wrap onto the next row are masked off.
static u32 FloodWindowShape(u32 seed, u32 shape)
{
	u32 spread;

	seed &= shape;
	do
	{
		spread = seed;
		seed |= (spread << MAX_FOLLOWER_SPAN) | (spread >> MAX_FOLLOWER_SPAN)
			  | ((spread << 1) & ~FOLLOWER_WINDOW_LEFT_COLUMN)
			  | ((spread >> 1) & ~(FOLLOWER_WINDOW_LEFT_COLUMN << (MAX_FOLLOWER_SPAN - 1)));
		seed &= shape;
	} while (seed != spread);

	return seed;
}

// Like FloodWindowShape, but only sideways along each row.
static u32 FloodWindowRows(u32 seed, u32 shape)
{
	u32 spread;

	seed &= shape;
	do
	{
		spread = seed;
		seed |= ((spread << 1) & ~FOLLOWER_WINDOW_LEFT_COLUMN)
			  | ((spread >> 1) & ~(FOLLOWER_WINDOW_LEFT_COLUMN << (MAX_FOLLOWER_SPAN - 1)));
		seed &= shape;
	} while (seed != spread);

	return seed;
}

static bool8 DoesScreenRectHitRects(s32 left, s32 top, s32 width, s32 height, const struct ScreenRect* rects, u32 count)
{
	u32 i;

	for (i = 0; i < count; ++i)
	{
		if (left < rects[i].right && left + width > rects[i].left && top < rects[i].bottom && top + height > rects[i].top)
			return TRUE;
	}

	return FALSE;
}

static struct Sprite* GetFollowerMonSprite(void)
{
	struct EventObject* eventObj = &gEventObjects[gFollowerState.objId];

	if (!IsMonFollowerActive() || !eventObj->active || eventObj->spriteId >= MAX_SPRITES)
		return NULL;

	return &gSprites[eventObj->spriteId];
}

static void AddStrip(struct Subsprite* piece, s32 x, s32 y, u32 tileOffset, u32 widthInTiles, u8 priority)
{
	piece->x = x;
	piece->y = y;
	piece->shape = (widthInTiles == 1) ? ST_OAM_SQUARE : ST_OAM_H_RECTANGLE;
	piece->size = (widthInTiles == 4) ? 1 : 0; // 8x8, 16x8 or 32x8
	piece->tileOffset = tileOffset;
	piece->priority = priority;
}

enum
{
	PIECE_NORMAL,
	PIECE_RAISED,
	PIECE_HIDDEN,
};

// Returns how many strips were written, or -1 if nothing has to be raised or hidden.
static s32 SplitFollowerAroundBackTiles(const struct Sprite* sprite, const struct ScreenRect* overrideRects, u32 numOverrideRects,
										s32 gridOriginX, s32 gridOriginY, struct Subsprite* pieces)
{
	u32 row, col, cols, rows;
	s32 centerX, centerY, width, height, firstTileX, firstTileY, footRow, numRows, tx, ty;
	u8 elevation, leftElevation = 0;
	struct TilesetData tilesets;
	const struct EventObject* follower = &gEventObjects[gFollowerState.objId];
	u32 hasTop = 0, hasDeck = 0, hasHigher = 0, hasLeft = 0, footRowBits, raise, hide; // Bit (ty * MAX_FOLLOWER_SPAN + tx) per window tile
	s8 tileRowOf[8], tileColOf[8]; // Tile each 8x8 piece row/column is judged by
	bool8 hFlip, vFlip, anyChanged = FALSE;
	u8 pieceState[8][8]; // 8x8 pieces of a 64x64 sprite
	s32 count = 0;

	width = gOamDimensions[sprite->oam.shape][sprite->oam.size].width;
	height = gOamDimensions[sprite->oam.shape][sprite->oam.size].height;
	centerX = sprite->pos1.x + sprite->pos2.x;
	centerY = sprite->pos1.y + sprite->pos2.y;

	if (sprite->coordOffsetEnabled)
	{
		centerX += gSpriteCoordOffsetX;
		centerY += gSpriteCoordOffsetY;
	}

	firstTileX = (centerX + sprite->centerToCornerVecX - gridOriginX) >> 4;
	firstTileY = (centerY + sprite->centerToCornerVecY - gridOriginY) >> 4;
	// The row under the middle of the feet, so a step moves it halfway through rather than on its first pixel
	footRow = (centerY + sprite->centerToCornerVecY + height - 8 - gridOriginY) >> 4;
	elevation = follower->currentElevation;
	if (elevation == 0 && ZCoordToPriority(follower->previousElevation) < sprite->oam.priority)
		leftElevation = follower->previousElevation;

	if (footRow - firstTileY >= MAX_FOLLOWER_SPAN)
		return -1;

	// Near Route 8's occluders the opposite split is needed, which BuildOamBufferWithOcclusion's loop does instead
	if (DoesScreenRectHitRects(gridOriginX + firstTileX * 16, gridOriginY + firstTileY * 16,
							   MAX_FOLLOWER_SPAN * 16, MAX_FOLLOWER_SPAN * 16, overrideRects, numOverrideRects))
		return -1;

	numRows = footRow - firstTileY + 1;
	GetTilesetData(&tilesets);

	for (ty = 0; ty < numRows; ++ty)
	{
		for (tx = 0; tx < MAX_FOLLOWER_SPAN; ++tx)
		{
			u16 block = GetGridBlock(firstTileX + tx, firstTileY + ty);
			u32 tileElevation = block >> GRID_ELEVATION_SHIFT;
			u32 bit = 1u << (ty * MAX_FOLLOWER_SPAN + tx);

			if (leftElevation != 0 && (tileElevation == leftElevation || tileElevation == BRIDGE_ELEVATION))
			{
				if (HasTopLayer(block, &tilesets))
					hasLeft |= bit;
			}
			else if (tileElevation == BRIDGE_ELEVATION)
			{
				if (HasTopLayer(block, &tilesets))
					hasDeck |= bit;
			}
			else if (tileElevation > elevation)
			{
				if (elevation != 0) // Stairs keep no elevation of their own, so nothing is known to be higher
					hasHigher |= bit;
			}
			else if (HasTopLayer(block, &tilesets))
			{
				hasTop |= bit;
			}
		}
	}

	// Shapes reaching the foot row are in front
	footRowBits = FOLLOWER_WINDOW_ROW << ((numRows - 1) * MAX_FOLLOWER_SPAN);
	raise = (hasTop & ~FloodWindowShape(footRowBits, hasTop)) | hasLeft;
	hide = FloodWindowRows(hasDeck, hasDeck | hasHigher) & hasHigher;
	if (raise == 0 && hide == 0)
		return -1;

	cols = width / 8;
	rows = height / 8;
	hFlip = (sprite->oam.matrixNum & ST_OAM_HFLIP) != 0;
	vFlip = (sprite->oam.matrixNum & ST_OAM_VFLIP) != 0;

	// Flipping mirrors whole rows and columns, so each piece row and column maps to one tile row and column
	for (row = 0; row < rows; ++row)
	{
		s32 pieceY = sprite->centerToCornerVecY + row * 8;
		s32 top = centerY + (vFlip ? -(pieceY + 8) : pieceY) - gridOriginY;

		tileRowOf[row] = ((top + 4) >> 4) - firstTileY;
	}

	for (col = 0; col < cols; ++col)
	{
		s32 pieceX = sprite->centerToCornerVecX + col * 8;
		s32 left = centerX + (hFlip ? -(pieceX + 8) : pieceX) - gridOriginX;

		tileColOf[col] = ((left + 4) >> 4) - firstTileX;
	}

	for (row = 0; row < rows; ++row)
	{
		ty = tileRowOf[row];
		for (col = 0; col < cols; ++col)
		{
			u32 bit;

			tx = tileColOf[col];
			pieceState[row][col] = PIECE_NORMAL;
			if (ty < 0 || ty >= MAX_FOLLOWER_SPAN || tx < 0 || tx >= MAX_FOLLOWER_SPAN)
				continue;

			bit = 1u << (ty * MAX_FOLLOWER_SPAN + tx);
			if (hide & bit)
				pieceState[row][col] = PIECE_HIDDEN;
			else if (raise & bit)
				pieceState[row][col] = PIECE_RAISED;
			else
				continue;

			anyChanged = TRUE;
		}
	}

	if (!anyChanged)
		return -1;

	// Runs of the same state in a row share one strip. Sheet tiles are laid out row by row, so a run's
	// tiles are consecutive, and the engine flips each strip by its own width.
	for (row = 0; row < rows; ++row)
	{
		for (col = 0; col < cols;)
		{
			u32 run = 1, take;
			u8 state = pieceState[row][col];

			while (col + run < cols && run < 4 && pieceState[row][col + run] == state)
				++run;

			take = (run >= 4) ? 4 : (run >= 2) ? 2 : 1;
			if (state != PIECE_HIDDEN)
				AddStrip(&pieces[count++], sprite->centerToCornerVecX + col * 8, sprite->centerToCornerVecY + row * 8,
						 row * cols + col, take, (state == PIECE_RAISED) ? sprite->oam.priority - 1 : sprite->oam.priority);
			col += take;
		}
	}

	return count;
}

// Far enough that a 64x64 follower's 5x5 tile window, which can hang off the screen, still sees every override in it
#define OVERRIDE_SCREEN_MARGIN 96

// Route 8's overrides on or near the screen, in screen pixels, so most sprites can be ruled out with a few compares.
static u32 GetOverrideScreenRects(s32 gridOriginX, s32 gridOriginY, struct ScreenRect* rects)
{
	u32 i, count = 0;

	for (i = 0; i < ARRAY_COUNT(sRoute8LayerOverrides); ++i)
	{
		const struct MetatileLayerOverride* override = &sRoute8LayerOverrides[i];
		s32 left = gridOriginX + (override->x + MAP_OFFSET) * 16;
		s32 top = gridOriginY + (override->y + MAP_OFFSET) * 16;
		s32 right = left + override->width * 16;
		s32 bottom = top + override->height * 16;

		if (right <= -OVERRIDE_SCREEN_MARGIN || bottom <= -OVERRIDE_SCREEN_MARGIN
		|| left >= DISPLAY_WIDTH + OVERRIDE_SCREEN_MARGIN || top >= DISPLAY_HEIGHT + OVERRIDE_SCREEN_MARGIN)
			continue;

		rects[count].left = left;
		rects[count].top = top;
		rects[count].right = right;
		rects[count].bottom = bottom;
		++count;
	}

	return count;
}

static bool8 DoesSpriteTouchScreenRects(const struct Sprite* sprite, const struct ScreenRect* rects, u32 count)
{
	s32 x = sprite->pos1.x + sprite->pos2.x + sprite->centerToCornerVecX;
	s32 y = sprite->pos1.y + sprite->pos2.y + sprite->centerToCornerVecY;
	s32 width = gOamDimensions[sprite->oam.shape][sprite->oam.size].width;
	s32 height = gOamDimensions[sprite->oam.shape][sprite->oam.size].height;

	if (sprite->coordOffsetEnabled)
	{
		x += gSpriteCoordOffsetX;
		y += gSpriteCoordOffsetY;
	}

	// Padded by the sprite's size on every side, which covers it flipped wherever its centre is
	return DoesScreenRectHitRects(x - width, y - height, width * 3, height * 3, rects, count);
}

/*
Every visible, plain sprite whose centre is within 32px of the box around the overrides: anything the split can apply
to (32x32 at most) is. This runs over all 64 sprites every frame on Route 8, where a frame has almost no time to spare,
so it reads the raw flag and attribute halfwords and walks a pointer; written as a plain loop over the sprite index,
GCC multiplied out each sprite's address and spilled more, at ~35 instructions a sprite.
*/
__attribute__((noinline, optimize("O2"))) static u32 FindSpritesNearRects(const struct ScreenRect* rects, u32 numRects, u8* out)
{
	struct ScreenRect box = rects[0];
	struct Sprite* sprite;
	u32 i, spriteId, count = 0;

	for (i = 1; i < numRects; ++i)
	{
		box.left = min(box.left, rects[i].left);
		box.top = min(box.top, rects[i].top);
		box.right = max(box.right, rects[i].right);
		box.bottom = max(box.bottom, rects[i].bottom);
	}

	box.left -= 32;
	box.top -= 32;
	box.right += 32;
	box.bottom += 32;

	for (sprite = gSprites, spriteId = 0; sprite < &gSprites[MAX_SPRITES]; ++sprite, ++spriteId)
	{
		u32 flags = *((const u8*) sprite + 0x3E); // inUse 1, coordOffsetEnabled 2, invisible 4
		s32 x, y;

		if ((flags & 5) != 1 // In use and visible
		|| (*(const AliasedU16*) &sprite->oam & 0x2F00) != 0) // Affine, blended (the fog) or 8bpp
			continue;

		x = sprite->pos1.x + sprite->pos2.x;
		y = sprite->pos1.y + sprite->pos2.y;
		if (flags & 2)
		{
			x += gSpriteCoordOffsetX;
			y += gSpriteCoordOffsetY;
		}

		if (x >= box.left && x < box.right && y >= box.top && y < box.bottom)
			out[count++] = spriteId;
	}

	return count;
}

__attribute__((optimize("O2"))) void BuildOamBufferWithOcclusion(void)
{
	struct SplitBuffers buffers;
	struct ScreenRect overrideRects[ARRAY_COUNT(sRoute8LayerOverrides)];
	u8 nearSprites[MAX_SPRITES]; // Ids, not pointers: this frame sits deep in a shallow stack
	u32 i, numSplit = 0, numOverrideRects = 0, numNear;
	s32 gridOriginX = 0, gridOriginY = 0;
	bool8 oamLoadDisabled, onRoute8 = IsOnRoute8();
	struct Sprite* follower = GetFollowerMonSprite();

	if (!onRoute8 && follower == NULL)
	{
		BuildOamBuffer();
		return;
	}

	// The engine function writes halfwords, so the upper halves must be discarded.
	SetSpritePosToOffsetMapCoords(&gridOriginX, &gridOriginY, 0, 0);
	gridOriginX = (s16) gridOriginX + gSpriteCoordOffsetX;
	gridOriginY = (s16) gridOriginY + gSpriteCoordOffsetY;

	if (onRoute8)
		numOverrideRects = GetOverrideScreenRects(gridOriginX, gridOriginY, overrideRects);

	if (follower != NULL)
	{
		u8 priority;
		s32 numPieces;

		if (follower->inUse && !follower->invisible
		&& follower->oam.affineMode == ST_OAM_AFFINE_OFF
		&& GetSingleBlockPriority(follower, &priority) && priority == 2
		&& (numPieces = SplitFollowerAroundBackTiles(follower, overrideRects, numOverrideRects, gridOriginX, gridOriginY, buffers.followerPieces)) >= 0)
		{
			buffers.saved[0].sprite = follower;
			buffers.saved[0].subspriteTables = follower->subspriteTables;
			buffers.saved[0].subspriteTableNum = follower->subspriteTableNum;
			buffers.saved[0].subspriteMode = follower->subspriteMode;
			buffers.saved[0].appendCopy = FALSE;
			buffers.tables[0][0].subspriteCount = 0;
			buffers.tables[0][0].subsprites = NULL;
			buffers.tables[0][1].subspriteCount = numPieces;
			buffers.tables[0][1].subsprites = buffers.followerPieces;
			follower->subspriteTables = buffers.tables[0];
			follower->subspriteTableNum = 1;
			follower->subspriteMode = SUBSPRITES_ON; // Each strip keeps its own priority
			numSplit = 1;
		}
	}

	numNear = (numOverrideRects != 0) ? FindSpritesNearRects(overrideRects, numOverrideRects, nearSprites) : 0;

	for (i = 0; i < numNear && numSplit < MAX_SPLIT_SPRITES; ++i)
	{
		struct Sprite* sprite = &gSprites[nearSprites[i]];
		s32 numFront;
		u8 priority;

		if (numSplit > 0 && sprite == buffers.saved[0].sprite && !buffers.saved[0].appendCopy)
			continue;

		if (gOamDimensions[sprite->oam.shape][sprite->oam.size].width > 32
		|| gOamDimensions[sprite->oam.shape][sprite->oam.size].height > 32
		|| !GetSingleBlockPriority(sprite, &priority)
		|| priority != 2 // Priority 1 (e.g. walkers on the bridge) is already above BG1
		|| !DoesSpriteTouchScreenRects(sprite, overrideRects, numOverrideRects))
			continue;

		numFront = SplitSpriteAroundOccluders(sprite, overrideRects, numOverrideRects, gridOriginX, gridOriginY, buffers.pieces[numSplit]);
		if (numFront < 0)
			continue;

		buffers.saved[numSplit].sprite = sprite;
		buffers.saved[numSplit].subspriteTables = sprite->subspriteTables;
		buffers.saved[numSplit].subspriteTableNum = sprite->subspriteTableNum;
		buffers.saved[numSplit].subspriteMode = sprite->subspriteMode;
		buffers.saved[numSplit].appendCopy = TRUE;

		// A count of 0 with a non-null list draws nothing, while still updating oam.x/y.
		buffers.tables[numSplit][0].subspriteCount = 0;
		buffers.tables[numSplit][0].subsprites = NULL;
		buffers.tables[numSplit][1].subspriteCount = numFront;
		buffers.tables[numSplit][1].subsprites = buffers.pieces[numSplit];
		sprite->subspriteTables = buffers.tables[numSplit];
		sprite->subspriteTableNum = 1;
		sprite->subspriteMode = SUBSPRITES_IGNORE_PRIORITY;
		++numSplit;
	}

	if (numSplit == 0)
	{
		BuildOamBuffer();
		return;
	}

	// Keep VBlank from copying a buffer that doesn't have the copies yet.
	oamLoadDisabled = gMain.oamLoadDisabled;
	gMain.oamLoadDisabled = TRUE;

	BuildOamBuffer();

	for (i = 0; i < numSplit; ++i)
	{
		struct Sprite* sprite = buffers.saved[i].sprite;

		sprite->subspriteTables = buffers.saved[i].subspriteTables;
		sprite->subspriteTableNum = buffers.saved[i].subspriteTableNum;
		sprite->subspriteMode = buffers.saved[i].subspriteMode;
	}

	AppendOccludedCopies(&buffers, numSplit);
	gMain.oamLoadDisabled = oamLoadDisabled;
}

// Replaces OverworldBasic's tail call to BuildOamBuffer (0x805659A, see hooks).
// OverworldBasic pushed lr on entry, so this returns straight to its caller.
void __attribute__((naked)) OverworldBasic_BuildOamBufferHook(void)
{
	asm_unified(
		"bl BuildOamBufferWithOcclusion\n"
		"pop {r0}\n"
		"bx r0\n");
}
