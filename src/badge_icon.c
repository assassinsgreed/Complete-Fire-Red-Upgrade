#include "defines.h"
#include "../include/malloc.h"
#include "../include/script.h"

extern void RecordGymTeam(u32 badge); //gym_team_memory.c

/*
badge_icon.c
	shows the badge just won in the centre of the screen while "PLAYER received the X Badge!" is up.
	Enters like a first-time Key Item (spin + grow + wobble), a shine sweeps across it, and it shrinks away when hidden.

	Script use:
		setvar 0x8000 <badge index 0-7, the badge flag minus 0x820>
		callasm ShowBadgeIcon
		msgbox <badge received text> MSG_NORMAL
		callasm HideBadgeIcon @ Doesn't wait for the shrink
*/

//The base ROM's trainer card badges: one 128x16 sheet, badge i in tile columns 2i..2i+1
#define gTrainerCardBadgesGfx ((const u8*) 0x08172780)
#define gTrainerCardBadgesPal ((const u16*) 0x083CD2C0)
#define BADGE_SHEET_WIDTH_TILES 16
#define NUM_BADGES 8
#define BADGE_SIZE 16
#define BADGE_TILES_SIZE (4 * TILE_SIZE_4BPP)

#define BADGE_ICON_TAG 0x5A0C
#define BADGE_ICON_X 120
#define BADGE_ICON_Y 64

//Badge palette: 1 white, 2-4 light to dark grey, 15 the black outline
#define PAL_WHITE 1
#define PAL_DARKEST_GREY 4

#define SHINE_START 22 //Frames after the badge appears
#define SHINE_STEP 2   //How far the band moves along x + y per frame
#define SHINE_FIRST (-4)
#define SHINE_LAST ((BADGE_SIZE - 1) * 2 + 4)
#define SHINE_PERIOD 90 //Frames from one sweep's start to the next

#define SHRINK_FRAMES 10
#define SHRINK_SPIN 6

#define tSpriteId   data[0]
#define tFrame      data[1]
#define tSegment    data[2]
#define tSegFrame   data[3]
#define tRotation   data[4] //1/256ths of a turn
#define tScale      data[5] //8.8 fixed point
#define tShrinking  data[6]
#define tShrinkFrame data[7]
#define tStartScale data[8]
#define tOrigLo     data[9]
#define tOrigHi     data[10]

struct AffineSegment
{
	s8 scaleDelta;
	s8 rotationDelta;
	u8 frames;
};

//The Key Item / TM "obtained" anim from scripting.c, grown to 3x instead of 2x since the badge art is only 16x16.
//Run by hand rather than as an affine anim so the shrink can start from wherever the wobble is.
static const struct AffineSegment sBadgeIconSegments[] =
{
	{0, 0, 1},     //Upside down for a frame
	{32, -8, 16},  //Triple in size while turning upright
	{0, -3, 8},
	{0, 3, 16},
	{0, -3, 16},
	{0, 3, 16},
	{0, -3, 8},
};

static const struct OamData sBadgeIconOam =
{
	.affineMode = ST_OAM_AFFINE_DOUBLE,
	.shape = SPRITE_SHAPE(32x32),
	.size = SPRITE_SIZE(32x32),
	.priority = 0,
};

static const struct SpriteTemplate sBadgeIconTemplate =
{
	.tileTag = BADGE_ICON_TAG,
	.paletteTag = BADGE_ICON_TAG,
	.oam = &sBadgeIconOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCallbackDummy,
};

//Sheet tiles holding the badge (top-left, top-right, bottom-left, bottom-right) in the 4x4-tile sheet
static const u8 sBadgeTileSlots[] = {5, 6, 9, 10};

static u8* GetOriginalTiles(struct Task* task)
{
	return (u8*) ((u16) task->tOrigLo | ((u32) (u16) task->tOrigHi << 16));
}

//The 2x2-tile badge goes in the middle of an empty 32x32 sheet, so at 3x it still fits the 64x64 double-size box.
//Returns the badge's own 4 tiles, kept for redrawing the shine.
static u8* LoadBadgeIconSheet(u32 badge)
{
	u8* allBadges = Malloc(BADGE_SHEET_WIDTH_TILES * 2 * TILE_SIZE_4BPP);
	u8* sheetData = AllocZeroed(16 * TILE_SIZE_4BPP);
	u8* badgeTiles = Malloc(BADGE_TILES_SIZE);
	struct SpriteSheet sheet = {sheetData, 16 * TILE_SIZE_4BPP, BADGE_ICON_TAG};

	LZ77UnCompWram(gTrainerCardBadgesGfx, allBadges);
	for (u32 i = 0; i < 4; ++i)
	{
		const u8* src = &allBadges[((i / 2) * BADGE_SHEET_WIDTH_TILES + badge * 2 + i % 2) * TILE_SIZE_4BPP];
		Memcpy(&badgeTiles[i * TILE_SIZE_4BPP], src, TILE_SIZE_4BPP);
		Memcpy(&sheetData[sBadgeTileSlots[i] * TILE_SIZE_4BPP], src, TILE_SIZE_4BPP);
	}

	LoadSpriteSheet(&sheet); //Copies straight into VRAM, so the sheet can go
	Free(sheetData);
	Free(allBadges);
	return badgeTiles;
}

static u32 ShineColour(u32 colour, s32 distance)
{
	if (colour == 0 || colour > PAL_DARKEST_GREY) //Transparent and the outline stay put
		return colour;

	if (distance <= 1)
		return PAL_WHITE;
	if (distance == 2 && colour > PAL_WHITE)
		return colour - 1; //Soft edge: one shade lighter

	return colour;
}

//A diagonal band (constant x + y) centred on bandPos. Out of range redraws the plain badge.
static void DrawBadgeShine(struct Sprite* sprite, const u8* original, s32 bandPos)
{
	u32 shined[BADGE_TILES_SIZE / 4];
	u8* dest = (u8*) shined;

	for (u32 i = 0; i < BADGE_TILES_SIZE; ++i)
	{
		u32 tile = i / TILE_SIZE_4BPP;
		u32 y = (tile / 2) * 8 + (i % TILE_SIZE_4BPP) / 4;
		u32 x = (tile % 2) * 8 + (i % 4) * 2;
		s32 distLeft = (s32) (x + y) - bandPos;
		s32 distRight = distLeft + 1;
		u32 left = ShineColour(original[i] & 0xF, distLeft < 0 ? -distLeft : distLeft);
		u32 right = ShineColour(original[i] >> 4, distRight < 0 ? -distRight : distRight);

		dest[i] = left | (right << 4);
	}

	//VRAM takes no byte writes, so build the tiles in RAM and copy them as words
	for (u32 i = 0; i < 4; ++i)
		CpuCopy32(&shined[i * TILE_SIZE_4BPP / 4],
				  (void*) (OBJ_VRAM0 + (sprite->oam.tileNum + sBadgeTileSlots[i]) * TILE_SIZE_4BPP), TILE_SIZE_4BPP);
}

//Takes the on-screen scale: the ROM's SetOamMatrixRotationScaling does the 0x10000 / scale itself
static void SetBadgeIconMatrix(struct Sprite* sprite, u32 scale, u32 rotation)
{
	SetOamMatrixRotationScaling(sprite->oam.matrixNum, scale, scale, (rotation & 0xFF) << 8);
}

static void DestroyBadgeIcon(u8 taskId)
{
	struct Task* task = &gTasks[taskId];
	struct Sprite* sprite = &gSprites[task->tSpriteId];

	FreeSpriteOamMatrix(sprite);
	DestroySprite(sprite);
	FreeSpriteTilesByTag(BADGE_ICON_TAG);
	FreeSpritePaletteByTag(BADGE_ICON_TAG);
	Free(GetOriginalTiles(task));
	DestroyTask(taskId);
}

static void Task_BadgeIcon(u8 taskId)
{
	struct Task* task = &gTasks[taskId];
	struct Sprite* sprite = &gSprites[task->tSpriteId];

	if (task->tShrinking)
	{
		u32 f = ++task->tShrinkFrame;
		u32 scale = (task->tStartScale * (SHRINK_FRAMES * SHRINK_FRAMES - f * f)) / (SHRINK_FRAMES * SHRINK_FRAMES); //Ease in

		if (f >= SHRINK_FRAMES || scale < 0x10)
		{
			DestroyBadgeIcon(taskId);
			return;
		}

		task->tRotation += SHRINK_SPIN;
		SetBadgeIconMatrix(sprite, scale, task->tRotation);
		return;
	}

	if (task->tSegment < (s16) ARRAY_COUNT(sBadgeIconSegments))
	{
		const struct AffineSegment* seg = &sBadgeIconSegments[task->tSegment];

		task->tScale += seg->scaleDelta;
		task->tRotation += seg->rotationDelta;
		SetBadgeIconMatrix(sprite, task->tScale, task->tRotation);

		if (++task->tSegFrame >= seg->frames)
		{
			task->tSegFrame = 0;
			task->tSegment++;
		}
	}

	if (task->tFrame >= SHINE_START)
	{
		s32 bandPos = SHINE_FIRST + (task->tFrame - SHINE_START) * SHINE_STEP;

		if (bandPos <= SHINE_LAST + SHINE_STEP) //One extra step clears the band off the far corner
			DrawBadgeShine(sprite, GetOriginalTiles(task), bandPos);
	}

	if (++task->tFrame >= SHINE_START + SHINE_PERIOD) //Wrapping also keeps the s16 from overflowing on a long wait
		task->tFrame = SHINE_START;
}

void ShowBadgeIcon(void)
{
	struct SpritePalette pal = {gTrainerCardBadgesPal, BADGE_ICON_TAG};
	u32 badge = Var8000;
	u8 spriteId, taskId;
	u8* original;
	struct Task* task;

	//Every gym's badge script comes through here, so it doubles as the "badge just won" hook
	RecordGymTeam(badge);

	if (badge >= NUM_BADGES || FindTaskIdByFunc(Task_BadgeIcon) != 0xFF)
		return;

	original = LoadBadgeIconSheet(badge);
	LoadSpritePalette(&pal);

	spriteId = CreateSprite(&sBadgeIconTemplate, BADGE_ICON_X, BADGE_ICON_Y, 0); //Allocates the OAM matrix itself
	taskId = (spriteId < MAX_SPRITES) ? CreateTask(Task_BadgeIcon, 80) : 0xFF;
	if (taskId == 0xFF)
	{
		if (spriteId < MAX_SPRITES)
		{
			FreeSpriteOamMatrix(&gSprites[spriteId]);
			DestroySprite(&gSprites[spriteId]);
		}
		FreeSpriteTilesByTag(BADGE_ICON_TAG);
		FreeSpritePaletteByTag(BADGE_ICON_TAG);
		Free(original);
		return;
	}

	gSprites[spriteId].affineAnimPaused = TRUE; //The task owns the matrix
	gSprites[spriteId].affineAnimEnded = TRUE;

	task = &gTasks[taskId];
	task->tSpriteId = spriteId;
	task->tRotation = 128; //Upside down
	task->tScale = 0x100;
	task->tOrigLo = (u32) original;
	task->tOrigHi = (u32) original >> 16;
	SetBadgeIconMatrix(&gSprites[spriteId], task->tScale, task->tRotation);
}

void HideBadgeIcon(void)
{
	u8 taskId = FindTaskIdByFunc(Task_BadgeIcon);
	struct Task* task;

	if (taskId == 0xFF)
		return;

	task = &gTasks[taskId];
	if (!task->tShrinking)
	{
		DrawBadgeShine(&gSprites[task->tSpriteId], GetOriginalTiles(task), SHINE_LAST + 8); //Don't freeze mid-shine
		task->tShrinking = TRUE;
		task->tShrinkFrame = 0;
		task->tStartScale = task->tScale;
	}
}
