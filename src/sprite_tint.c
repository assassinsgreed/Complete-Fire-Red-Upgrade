#include "defines.h"
#include "../include/event_data.h"
#include "../include/pokemon.h"
#include "../include/constants/pokemon.h"
#include "../include/constants/species.h"

/*
sprite_tint.c - Tints each Pokemon's front and back sprite palette by a few bits of its personality.

Every personality-aware sprite palette lookup (battle, summary, PC, evolution, hatching, trade, Hall of Fame)
goes through the same Vanilla function, which is hooked by BPRE.Id. Gendered-forms and shinies are also handled.
The Pokedex and intro pass personality 0, which is an untinted bucket.
*/

// scripts/make.py reads these from the hooks the base ROM has at 0x80440F4 and 0x8044180
const u32* __attribute__((long_call)) DPE_GetFrontSpritePalFromSpeciesAndPersonality(u16 species, u32 otId, u32 personality);
const struct CompressedSpritePalette* __attribute__((long_call)) DPE_GetMonSpritePalStructFromOtIdPersonality(u16 species, u32 otId, u32 personality);

#define TINT_STRENGTH 10 // Out of 32
#define TINT_DARKNESS -3 // Sixteenths added to the brightness the tint is matched to
#define TINT_SATURATION_GAIN 16 // Sixteenths a colour's saturation may grow by, so a tint can't turn a muted colour neon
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

struct SpriteTint
{
	u8 red, green, blue; // A zero colour leaves the sprite untinted
};

// One entry per value of the personality's tint bits.
static const struct SpriteTint sSpriteTints[(PERSONALITY_TINT_MASK >> PERSONALITY_TINT_SHIFT) + 1] =
{
	{ 0,  0,  0}, // Untinted
	{ 0,  0,  0}, // Untinted
	{ 0,  0,  0}, // Untinted
	{ 0,  0,  0}, // Untinted
	{31, 17, 21}, // Rose
	{31, 17, 13}, // Coral
	{30, 22, 11}, // Amber
	{27, 25, 12}, // Gold
	{21, 27, 12}, // Lime
	{12, 26, 17}, // Jade
	{11, 25, 25}, // Teal
	{13, 21, 31}, // Sky
	{13, 16, 31}, // Cobalt
	{18, 15, 31}, // Indigo
	{24, 15, 30}, // Violet
	{30, 15, 27}, // Orchid
};

static s32 Luma(s32 red, s32 green, s32 blue)
{
	return (red * 77 + green * 150 + blue * 29) >> 8;
}

// Moves the channel TINT_STRENGTH/32 of the way toward the tint at the colour's own brightness, so outlines
// stay dark and highlights stay light. The shift floors toward negative infinity on purpose.
static s32 BlendChannel(s32 channel, s32 tintChannel, s32 luma, s32 tintLuma)
{
	s32 target = (tintChannel * luma * (16 + TINT_DARKNESS)) / (tintLuma * 16);

	if (target > 31)
		target = 31;

	return channel + (((target - channel) * TINT_STRENGTH) >> 5);
}

static s32 Saturation(s32 red, s32 green, s32 blue)
{
	s32 max = red, min = red;

	if (green > max) max = green;
	if (green < min) min = green;
	if (blue > max) max = blue;
	if (blue < min) min = blue;

	return max - min;
}

static s32 PullTowardGrey(s32 channel, s32 grey, s32 limit, s32 saturation)
{
	channel = grey + ((channel - grey) * limit) / saturation;

	if (channel < 0)
		return 0;
	if (channel > 31)
		return 31;
	return channel;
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
	const struct SpriteTint* tint;
	s32 tintLuma;
	u32 i;

	// An egg's colour would give away what it hatches into
	if (FlagGet(FLAG_OPTIONS_SPRITE_TINTS_OFF) || species == SPECIES_NONE || species == SPECIES_EGG)
		return lzPalette;

	tint = &sSpriteTints[(personality & PERSONALITY_TINT_MASK) >> PERSONALITY_TINT_SHIFT];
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
		s32 saturationLimit = Saturation(red, green, blue);
		s32 saturation;

		saturationLimit += (saturationLimit * TINT_SATURATION_GAIN) / 16;
		red = BlendChannel(red, tint->red, luma, tintLuma);
		green = BlendChannel(green, tint->green, luma, tintLuma);
		blue = BlendChannel(blue, tint->blue, luma, tintLuma);

		saturation = Saturation(red, green, blue);
		if (saturation > saturationLimit)
		{
			s32 grey = Luma(red, green, blue);
			red = PullTowardGrey(red, grey, saturationLimit, saturation);
			green = PullTowardGrey(green, grey, saturationLimit, saturation);
			blue = PullTowardGrey(blue, grey, saturationLimit, saturation);
		}

		palette[i] = (colour & 0x8000) | red | (green << 5) | (blue << 10);
	}

	return StoreAsLiteralLZ77(palette);
}

// Hooked over vanilla GetMonSpritePalFromSpeciesAndPersonality
const u32* GetMonSpritePalFromSpeciesAndPersonality_SpriteTint(u16 species, u32 otId, u32 personality)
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
// which loads both Pokemon at once, would show the second of a species with the first's tint. Callers build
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
const struct CompressedSpritePalette* GetMonSpritePalStructFromOtIdPersonality_SpriteTint(u16 species, u32 otId, u32 personality)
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
