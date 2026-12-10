#include "defines.h"

/*
Replaces vanilla SortSprites (0x8006CF8). Vanilla re-derives both sprites' adjusted y and
priority on every comparison of its insertion sort; this computes one key per sprite first.
The swap condition (priority greater, or equal priority and y smaller) becomes key1 > key2
with key = priority << 9 | (255 - y), and y lies in [-127, 159], so the order is identical.
*/

typedef u32 __attribute__((may_alias)) AliasedU32;

extern u16 sSpritePriorities[MAX_SPRITES];
extern u8 sSpriteOrder[MAX_SPRITES];

__attribute__((optimize("O2")))
void NewSortSprites(void)
{
	u32 keys[MAX_SPRITES];
	u32 i;
	const struct Sprite* sprite = gSprites;

	for (i = 0; i < MAX_SPRITES; ++i, ++sprite)
	{
		u32 word0 = *(const AliasedU32*) &sprite->oam;
		s32 y = word0 & 0xFF;

		if (y > 159)
			y -= 256;
		else if (y > 128 && (word0 & 0xC0000300) == 0xC0000300 && !(word0 & 0x4000)) // Double-size 64px affine square/tall sprite wrapping past the top
			y -= 256;

		keys[i] = (sSpritePriorities[i] << 9) | (255 - y);
	}

	for (i = 1; i < MAX_SPRITES; ++i)
	{
		u32 j = i;
		u32 cur = sSpriteOrder[j];
		u32 curKey = keys[cur];

		while (j > 0 && keys[sSpriteOrder[j - 1]] > curKey)
		{
			sSpriteOrder[j] = sSpriteOrder[j - 1];
			--j;
		}

		sSpriteOrder[j] = cur;
	}
}

#define TOTAL_OBJ_TILE_COUNT 1024
#define gReservedSpriteTileCount (*(u16*) 0x2021B46)
#define sSpriteTileAllocBitmap ((u8*) 0x2021B48)
#define IS_TILE_ALLOCATED(i) ((sSpriteTileAllocBitmap[(i) / 8] >> ((i) % 8)) & 1)

/*
Replaces vanilla AllocSpriteTiles (0x8007434), which tests the 1024-tile bitmap one bit at a time; every
sprite created with its own tiles (grass rustles, every step) paid for a walk past all the allocated ones.
This skips whole bytes where it can and returns the same first-fit start. A run that would pass tile 1023
fails at once: vanilla would go on scanning, but every later start could only end further out.
*/
__attribute__((optimize("O2")))
s16 NewAllocSpriteTiles(u16 tileCount)
{
	u32 i, start, end;

	if (tileCount == 0)
	{
		for (i = gReservedSpriteTileCount; i < TOTAL_OBJ_TILE_COUNT; ++i)
			sSpriteTileAllocBitmap[i / 8] &= ~(1 << (i % 8));

		return 0;
	}

	i = gReservedSpriteTileCount;

	for (;;)
	{
		while (i < TOTAL_OBJ_TILE_COUNT && IS_TILE_ALLOCATED(i))
			i += (i % 8 == 0 && sSpriteTileAllocBitmap[i / 8] == 0xFF) ? 8 : 1;

		start = i;
		end = start + tileCount;

		if (end > TOTAL_OBJ_TILE_COUNT)
			return -1;

		for (++i; i < end && !IS_TILE_ALLOCATED(i); )
			i += (i % 8 == 0 && sSpriteTileAllocBitmap[i / 8] == 0) ? 8 : 1;

		if (i >= end)
			break;
	}

	for (i = start; i < end; ++i)
	{
		if (i % 8 == 0 && end - i >= 8)
		{
			sSpriteTileAllocBitmap[i / 8] = 0xFF;
			i += 7;
		}
		else
			sSpriteTileAllocBitmap[i / 8] |= 1 << (i % 8);
	}

	return start;
}
