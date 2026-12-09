#include "defines.h"
#include "../include/gpu_regs.h"
#include "../include/malloc.h"
#include "../include/script.h"
#include "../include/constants/rgb.h"
#include "../include/gba/io_reg.h"

/*
orb_symbol.c
	the Blue Orb alpha / Red Orb omega symbol that swells out of the centre of the screen
	and whites it out when the orb reacts before the Kyogre / Groudon battle.

	Script use (the screen is left fully white, like fadescreen FADEOUT_WHITE):
		callasm ShowBlueOrbSymbol
		waitstate
*/

extern const u8 Alpha_SymbolTiles[];
extern const u8 Alpha_SymbolPal[];
extern const u8 Omega_SymbolTiles[];
extern const u8 Omega_SymbolPal[];

#define ORB_SYMBOL_TAG 0x5A0B

#define GROW_FRAMES 48
#define SCALE_START 0x80   //0.5x, 8.8 fixed point
#define SCALE_END   0x400  //4x: the art is centred in a 64x64 double-size sprite, so 4x still fits its 128x128 box
#define WHITEN_START 20
#define SCREEN_FADE_START 32
#define HOLD_FRAMES 8

#define tState      data[0]
#define tFrame      data[1]
#define tSpriteId   data[2]
#define tOldBldCnt  data[3]
#define tOldBldAlpha data[4]

static const struct OamData sOrbSymbolOam =
{
	.affineMode = ST_OAM_AFFINE_DOUBLE,
	.objMode = ST_OAM_OBJ_BLEND,
	.shape = SPRITE_SHAPE(64x64),
	.size = SPRITE_SIZE(64x64),
	.priority = 0,
};

static const struct SpriteTemplate sOrbSymbolTemplate =
{
	.tileTag = ORB_SYMBOL_TAG,
	.paletteTag = ORB_SYMBOL_TAG,
	.oam = &sOrbSymbolOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCallbackDummy,
};

//The 32x32 particle art is copied into the middle of an empty 64x64 sheet. A 32x32 double-size
//sprite clips past 2x, and the symbol has to reach 4x.
static void LoadOrbSymbolSheet(const u8* compressedTiles)
{
	u8* art = Malloc(16 * TILE_SIZE_4BPP);
	u8* sheetData = AllocZeroed(64 * TILE_SIZE_4BPP);
	struct SpriteSheet sheet = {sheetData, 64 * TILE_SIZE_4BPP, ORB_SYMBOL_TAG};

	LZ77UnCompWram(compressedTiles, art);
	for (u32 ty = 0; ty < 4; ++ty)
		for (u32 tx = 0; tx < 4; ++tx)
			Memcpy(&sheetData[((ty + 2) * 8 + tx + 2) * TILE_SIZE_4BPP], &art[(ty * 4 + tx) * TILE_SIZE_4BPP], TILE_SIZE_4BPP);

	LoadSpriteSheet(&sheet); //Copies straight into VRAM, so the buffers can go
	Free(sheetData);
	Free(art);
}

static void SetOrbSymbolScale(struct Sprite* sprite, u32 frame)
{
	u32 left = GROW_FRAMES - frame;
	u32 scale = SCALE_END - ((SCALE_END - SCALE_START) * left * left) / (GROW_FRAMES * GROW_FRAMES); //Ease out
	u16 inverse = 0x10000 / scale;

	SetOamMatrix(sprite->oam.matrixNum, inverse, 0, 0, inverse);
}

static void SetOrbSymbolBlend(u32 frame)
{
	u32 eva = (frame >= 12) ? 16 : (frame * 16) / 12;
	u32 evb = 16 - eva / 2; //Ends at 16:8, so the symbol glows over the scene behind it

	SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(eva, evb));
}

static void WhitenOrbSymbol(u32 frame)
{
	u8 coeff;

	if (frame < WHITEN_START)
		return;

	coeff = ((frame - WHITEN_START) * 16) / (GROW_FRAMES - WHITEN_START);
	if (coeff > 16)
		coeff = 16;

	BlendPalette(0x100 + IndexOfSpritePaletteTag(ORB_SYMBOL_TAG) * 16, 16, coeff, RGB_WHITE);
}

static void Task_OrbSymbol(u8 taskId)
{
	struct Task* task = &gTasks[taskId];
	struct Sprite* sprite = &gSprites[task->tSpriteId];

	switch (task->tState) {
		case 0:
			SetOrbSymbolScale(sprite, task->tFrame);
			SetOrbSymbolBlend(task->tFrame);
			WhitenOrbSymbol(task->tFrame);

			if (task->tFrame == SCREEN_FADE_START)
			{
				//The symbol's own palette is left out: the fade would undo WhitenOrbSymbol every other frame
				u32 symbolPal = 1 << (16 + IndexOfSpritePaletteTag(ORB_SYMBOL_TAG));
				BeginNormalPaletteFade(0xFFFFFFFF & ~symbolPal, 1, 0, 16, RGB_WHITE);
			}

			if (++task->tFrame > GROW_FRAMES)
			{
				task->tFrame = 0;
				task->tState++;
			}
			break;
		case 1:
			if (!gPaletteFade->active && ++task->tFrame >= HOLD_FRAMES)
			{
				FreeSpriteOamMatrix(sprite);
				DestroySprite(sprite);
				FreeSpriteTilesByTag(ORB_SYMBOL_TAG);
				FreeSpritePaletteByTag(ORB_SYMBOL_TAG);
				SetGpuReg(REG_OFFSET_BLDCNT, task->tOldBldCnt);
				SetGpuReg(REG_OFFSET_BLDALPHA, task->tOldBldAlpha);
				DestroyTask(taskId);
				EnableBothScriptContexts();
			}
			break;
	}
}

static void StartOrbSymbol(const u8* tiles, const u8* pal)
{
	struct CompressedSpritePalette spritePal = {pal, ORB_SYMBOL_TAG};
	u8 taskId = CreateTask(Task_OrbSymbol, 80);
	struct Task* task = &gTasks[taskId];
	u8 spriteId;

	LoadOrbSymbolSheet(tiles);
	LoadCompressedSpritePalette(&spritePal);

	spriteId = CreateSprite(&sOrbSymbolTemplate, 120, 80, 0); //Allocates the OAM matrix itself
	gSprites[spriteId].affineAnimPaused = TRUE; //The task owns the matrix
	gSprites[spriteId].affineAnimEnded = TRUE;

	task->tSpriteId = spriteId;
	task->tOldBldCnt = GetGpuReg(REG_OFFSET_BLDCNT);
	task->tOldBldAlpha = GetGpuReg(REG_OFFSET_BLDALPHA);

	//Semi-transparent OBJs alpha blend whatever the effect bits say, as long as there's a second target
	SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BG2 | BLDCNT_TGT2_BG3 | BLDCNT_TGT2_BD);
	SetOrbSymbolScale(&gSprites[spriteId], 0);
	SetOrbSymbolBlend(0);
}

void ShowBlueOrbSymbol(void)
{
	StartOrbSymbol(Alpha_SymbolTiles, Alpha_SymbolPal);
}

void ShowRedOrbSymbol(void)
{
	StartOrbSymbol(Omega_SymbolTiles, Omega_SymbolPal);
}
