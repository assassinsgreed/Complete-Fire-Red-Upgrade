#include "defines.h"
#include "../include/event_data.h"
#include "../include/pokemon.h"
#include "../include/constants/species.h"

/*
nature_tint.c - Tints each Pokemon's front and back sprite palette by its nature.

Every personality-aware sprite palette lookup (battle, summary, PC, evolution, hatching, trade, Hall of Fame)
goes through the same Vanilla function, which is hooked by BPRE.Id. Gendered-forms and shinies are also handled.
The Pokedex and intro pass personality 0, which is Hardy, so they stay untinted.
*/

// scripts/make.py reads these from the hooks the base ROM has at 0x80440F4 and 0x8044180
const u32* __attribute__((long_call)) DPE_GetFrontSpritePalFromSpeciesAndPersonality(u16 species, u32 otId, u32 personality);
const struct CompressedSpritePalette* __attribute__((long_call)) DPE_GetMonSpritePalStructFromOtIdPersonality(u16 species, u32 otId, u32 personality);

#define TINT_STRENGTH 4 // Out of 16
#define PALETTE_COLOURS 16
#define DECOMPRESSION_BUFFER_SIZE 0x4000

// An LZ77 stream of nothing but literals: a 4-byte header, then a zero flag byte before each 8 bytes of data
#define LITERAL_LZ77_SIZE(dataSize) (4 + (dataSize) + (dataSize) / 8)

struct TintedPalette
{
	struct CompressedSpritePalette spritePal;
	u8 lz[LITERAL_LZ77_SIZE(PALETTE_COLOURS * sizeof(u16))];
};

// Callers decompress the palette they are handed into the start of gDecompressionBuffer straight away, so its
// last bytes are free until then. That window is also why one buffer is enough for every palette.
#define sTintedPalette ((struct TintedPalette*) (gDecompressionBuffer + DECOMPRESSION_BUFFER_SIZE - sizeof(struct TintedPalette)))

struct NatureTint
{
	u8 red, green, blue; // A zero colour marks a neutral nature
	s8 brightness;       // Sixteenths added to the brightness the tint is matched to
};

// The colour is 70% the raised stat's colour and 30% the lowered stat's. Attack is red, Defense yellow,
// Speed pink, Sp. Atk green and Sp. Def blue, with yellow and green at 60% saturation so they don't look neon.
// Lowering Attack or Sp. Atk lightens, lowering Defense or Sp. Def darkens, lowering Speed does neither.
static const struct NatureTint sNatureTints[NUM_NATURES] =
{
	[NATURE_LONELY]  = {30, 11,  6, -4}, // +Attack -Defense
	[NATURE_BRAVE]   = {31,  6, 10,  0}, // +Attack -Speed
	[NATURE_ADAMANT] = {25, 10,  6,  4}, // +Attack -Sp. Atk
	[NATURE_NAUGHTY] = {23,  6, 12, -4}, // +Attack -Sp. Def
	[NATURE_BOLD]    = {30, 19,  9,  4}, // +Defense -Attack
	[NATURE_RELAXED] = {30, 22, 15,  0}, // +Defense -Speed
	[NATURE_IMPISH]  = {24, 25, 11,  4}, // +Defense -Sp. Atk
	[NATURE_LAX]     = {21, 22, 17, -4}, // +Defense -Sp. Def
	[NATURE_TIMID]   = {31, 10, 18,  4}, // +Speed -Attack
	[NATURE_HASTY]   = {30, 16, 20, -4}, // +Speed -Defense
	[NATURE_JOLLY]   = {25, 16, 20,  4}, // +Speed -Sp. Atk
	[NATURE_NAIVE]   = {23, 12, 26, -4}, // +Speed -Sp. Def
	[NATURE_MODEST]  = {17, 18,  9,  4}, // +Sp. Atk -Attack
	[NATURE_MILD]    = {16, 25, 11, -4}, // +Sp. Atk -Defense
	[NATURE_QUIET]   = {17, 20, 15,  0}, // +Sp. Atk -Speed
	[NATURE_RASH]    = { 9, 20, 17, -4}, // +Sp. Atk -Sp. Def
	[NATURE_CALM]    = {12, 10, 23,  4}, // +Sp. Def -Attack
	[NATURE_GENTLE]  = {12, 16, 25, -4}, // +Sp. Def -Defense
	[NATURE_SASSY]   = {12, 12, 29,  0}, // +Sp. Def -Speed
	[NATURE_CAREFUL] = { 6, 16, 25,  4}, // +Sp. Def -Sp. Atk
};

static s32 Luma(s32 red, s32 green, s32 blue)
{
	return (red * 77 + green * 150 + blue * 29) >> 8;
}

// Moves the channel TINT_STRENGTH/16 of the way toward the tint at the colour's own brightness, so outlines
// stay dark and highlights stay light. The shift floors toward negative infinity on purpose.
static s32 BlendChannel(s32 channel, s32 tintChannel, s32 luma, s32 tintLuma, s32 brightness)
{
	s32 target = (tintChannel * luma * (16 + brightness)) / (tintLuma * 16);

	if (target > 31)
		target = 31;

	return channel + (((target - channel) * TINT_STRENGTH) >> 4);
}

static const u8* StoreAsLiteralLZ77(const u16* palette)
{
	const u8* src = (const u8*) palette;
	u8* dst = sTintedPalette->lz;
	u32 i, j;

	*dst++ = 0x10; // LZ77
	*dst++ = PALETTE_COLOURS * sizeof(u16); // 24-bit decompressed size
	*dst++ = 0;
	*dst++ = 0;

	for (i = 0; i < PALETTE_COLOURS * sizeof(u16) / 8; ++i)
	{
		*dst++ = 0; // The next 8 blocks are all literal bytes
		for (j = 0; j < 8; ++j)
			*dst++ = *src++;
	}

	return sTintedPalette->lz;
}

// Decompressing anything bigger than one 16-colour palette would overrun the stack buffers below
static bool8 IsPlainLZ77Palette(const u8* lzPalette)
{
	return lzPalette[0] == 0x10 && (lzPalette[1] | (lzPalette[2] << 8) | (lzPalette[3] << 16)) == PALETTE_COLOURS * sizeof(u16);
}

static const u8* TryTintPalette(const u8* lzPalette, u16 species, u32 personality)
{
	u16 palette[PALETTE_COLOURS];
	const struct NatureTint* tint;
	s32 tintLuma;
	u32 i;

	// An egg's colour would give its nature away before it hatches
	if (FlagGet(FLAG_OPTIONS_NATURE_TINTS_OFF) || species == SPECIES_NONE || species == SPECIES_EGG)
		return lzPalette;

	tint = &sNatureTints[GetNatureFromPersonality(personality)];
	if (tint->red == 0 && tint->green == 0 && tint->blue == 0)
		return lzPalette;

	if (!IsPlainLZ77Palette(lzPalette))
		return lzPalette;

	LZ77UnCompWram(lzPalette, palette);

	tintLuma = Luma(tint->red, tint->green, tint->blue);
	if (tintLuma == 0)
		tintLuma = 1;

	for (i = 1; i < PALETTE_COLOURS; ++i) // Colour 0 is transparent
	{
		u16 colour = palette[i];
		s32 red = colour & 0x1F;
		s32 green = (colour >> 5) & 0x1F;
		s32 blue = (colour >> 10) & 0x1F;
		s32 luma = Luma(red, green, blue);

		red = BlendChannel(red, tint->red, luma, tintLuma, tint->brightness);
		green = BlendChannel(green, tint->green, luma, tintLuma, tint->brightness);
		blue = BlendChannel(blue, tint->blue, luma, tintLuma, tint->brightness);
		palette[i] = (colour & 0x8000) | red | (green << 5) | (blue << 10);
	}

	return StoreAsLiteralLZ77(palette);
}

// Hooked over vanilla GetMonSpritePalFromSpeciesAndPersonality
const u32* GetMonSpritePalFromSpeciesAndPersonality_NatureTint(u16 species, u32 otId, u32 personality)
{
	const u32* lzPalette = DPE_GetFrontSpritePalFromSpeciesAndPersonality(species, otId, personality);

	return (const u32*) TryTintPalette((const u8*) lzPalette, species, personality);
}

// Species palette tags are the species, or the species + NUM_SPECIES when shiny. These offsets move a tag into
// windows that no sprite palette in the ROM or in CFRU uses.
#define SPECIES_PALETTE_TAG_COUNT (NUM_SPECIES * 2)
static const u16 sSpareTagOffsets[] = {0x7000, 0xA000};

static bool8 IsPaletteTagFreeFor(u16 tag, const u16* colours)
{
	u8 slot = IndexOfSpritePaletteTag(tag);
	const u16* loaded;
	u32 i;

	if (slot == 0xFF)
		return TRUE;

	loaded = &gPlttBufferUnfaded[(16 + slot) * PALETTE_COLOURS];
	for (i = 1; i < PALETTE_COLOURS; ++i) // Colour 0 is transparent
	{
		if (loaded[i] != colours[i])
			return FALSE;
	}

	return TRUE;
}

// LoadCompressedSpritePalette does nothing when a palette with the same tag is already loaded, so the trade scene,
// which loads both Pokemon at once, would show the second of a species with the first's nature. Callers build
// their sprite templates from the tag they're given, so moving the second palette to a spare tag is enough.
static u16 GetTagFreeForPalette(u16 tag, const u8* lzPalette)
{
	u16 colours[PALETTE_COLOURS];
	u32 i;

	if (IndexOfSpritePaletteTag(tag) == 0xFF || tag >= SPECIES_PALETTE_TAG_COUNT || !IsPlainLZ77Palette(lzPalette))
		return tag;

	LZ77UnCompWram(lzPalette, colours);
	if (IsPaletteTagFreeFor(tag, colours))
		return tag;

	for (i = 0; i < ARRAY_COUNT(sSpareTagOffsets); ++i)
	{
		if (IsPaletteTagFreeFor(tag + sSpareTagOffsets[i], colours))
			return tag + sSpareTagOffsets[i];
	}

	return tag;
}

// Hooked over vanilla GetMonSpritePalStructFromOtIdPersonality
const struct CompressedSpritePalette* GetMonSpritePalStructFromOtIdPersonality_NatureTint(u16 species, u32 otId, u32 personality)
{
	const struct CompressedSpritePalette* spritePal = DPE_GetMonSpritePalStructFromOtIdPersonality(species, otId, personality);
	const u8* lzPalette = TryTintPalette(spritePal->data, species, personality);
	u16 tag = GetTagFreeForPalette(spritePal->tag, lzPalette);

	if (lzPalette == spritePal->data && tag == spritePal->tag)
		return spritePal;

	sTintedPalette->spritePal.data = lzPalette;
	sTintedPalette->spritePal.tag = tag;
	return &sTintedPalette->spritePal;
}
