#include "defines.h"
#include "../include/event_data.h"
#include "../include/pokemon.h"
#include "../include/constants/pokemon.h"
#include "../include/constants/species.h"
#include "../include/new/sprite_tint.h"

/*
sprite_tint.c - Gives each Pokemon a small colour variation based on its personality.

The two hooks at the bottom of this file are used anywhere a Pokemon's sprite palette is loaded, such as battles,
the summary screen and the PC. DPE's palette functions are still called first, so gender differences and shinies
still work. The Pokedex and intro pass personality 0, which is untinted.
*/

// make.py fills these in from the hooks the base ROM already has at 0x80440F4 and 0x8044180
const u32* __attribute__((long_call)) DPE_GetFrontSpritePalFromSpeciesAndPersonality(u16 species, u32 otId, u32 personality);
const struct CompressedSpritePalette* __attribute__((long_call)) DPE_GetMonSpritePalStructFromOtIdPersonality(u16 species, u32 otId, u32 personality);

#define TINT_UNTINTED_COUNT 4 // 1 in 4 Pokemon are untinted
#define TINT_NEUTRAL_CHROMA 10 // Only colours this close to grey get the tint's cast

// Keep white Pokemon from looking dirty when a tint darkens them, without stopping bright colours like yellow from changing
#define TINT_HIGHLIGHT_FADE 12
#define TINT_HIGHLIGHT_FADE_CHROMA 12

// Whites need a stronger cast than greys, since they can only be tinted by lowering a channel
#define TINT_WHITE_CAST_WEIGHT 100
#define TINT_WHITE_CAST_START 16

#define PALETTE_COLOURS 16
#define DECOMPRESSION_BUFFER_SIZE 0x4000

// Size of an uncompressed palette wrapped as LZ77 data
#define LITERAL_LZ77_SIZE(dataSize) (4 + (dataSize) + (dataSize) / 8)

struct TintedPalette
{
	struct CompressedSpritePalette spritePal;
	u8 lz[LITERAL_LZ77_SIZE(PALETTE_COLOURS * sizeof(u16))];
};

// Kept at the end of gDecompressionBuffer, which is safe because callers decompress the palette to the start of the buffer right away
#define sTintedPalette ((struct TintedPalette*) (gDecompressionBuffer + DECOMPRESSION_BUFFER_SIZE - sizeof(struct TintedPalette)))

// Tints shift a Pokemon's existing colours rather than painting one colour over the whole sprite, so grey Pokemon don't all turn the same colour.
// Colours are adjusted in YIQ (brightness plus two colour values), with all values out of 256.
// Hue angles used below: 0 orange-red, 62 magenta, 136 blue, 200 cyan, 242 green, -45 yellow
struct SpriteTint
{
	s16 targetI, targetQ; // Hue that colours are pulled towards
	s16 pull; // Maximum pull, in radians
	s16 saturation;
	s16 brightness;
	s16 castI, castQ; // Added to greys and blacks, since they have no hue to pull
	s16 whiteCastI, whiteCastQ; // Separate cast for whites, since warm casts look yellow on white
	bool8 lightCastOnly; // Skip the cast on dark colours so dark Pokemon don't look washed out
};

// Generated from the values in each comment
static const struct SpriteTint sSpriteTints[] =
{
	{ 210,  147, 107, 256, 256,  348,  162,  348,  162, FALSE}, // Rosy: hue toward 35 by up to 24, cast 25 x1.5
	{-255,  -22, 107, 256, 256, -378,  -67, -378,  -67, FALSE}, // Cool: hue toward 185 by up to 24, cast 190 x1.5
	{ 256,    0,   0, 166, 256,  315, -220,    0,    0, FALSE}, // Faded: saturation x0.65, cast -35 x1.5, whites untouched
	{ 256,    0,   0, 302, 218,  192,  333,  192,  333, FALSE}, // Deep: saturation x1.18, brightness x0.85, cast 60 x1.5
	{ 252,   44,  45, 205, 230,  378,  -67,  176,  148, FALSE}, // Dusky: hue toward 10 by up to 10, saturation x0.8, brightness x0.9, cast -10 x1.5, white cast 40 x0.9
	{ 210, -147,  45, 271, 269,  294, -247,    0,    0, TRUE},  // Bright: hue toward -35 by up to 10, saturation x1.06, brightness x1.05, cast -40 x1.5, whites untouched
};

static s32 SquareRoot(s32 value)
{
	u32 root = 0, bit = 1 << 30, remainder = value;

	while (bit > remainder)
		bit >>= 2;

	while (bit != 0)
	{
		if (remainder >= root + bit)
		{
			remainder -= root + bit;
			root = (root >> 1) + bit;
		}
		else
		{
			root >>= 1;
		}
		bit >>= 2;
	}

	return root;
}

// Colours near the target hue or on the opposite side move the least, so blues don't get pulled round to green.
// The 333 makes the strongest pull match the tint's pull value
static void PullHue(s32* i, s32* q, const struct SpriteTint* tint)
{
	s32 magnitudeSquared = *i * *i + *q * *q;
	s32 magnitude, sine, cosine, angle, angleCosine, newI;

	if (magnitudeSquared == 0)
		return;

	magnitude = SquareRoot(magnitudeSquared);
	sine = (*i * tint->targetQ - *q * tint->targetI) / magnitude;
	cosine = (*i * tint->targetI + *q * tint->targetQ) / magnitude;
	angle = (tint->pull * ((sine * (256 + cosine)) / 333)) / 256;
	angleCosine = 256 - (angle * angle) / 512;

	newI = (*i * angleCosine - *q * angle) / 256;
	*q = (*q * angleCosine + *i * angle) / 256;
	*i = newI;
}

// Out of 64, dropping to 0 at black so outlines aren't tinted
static s32 CastLumaWeight(s32 luma, const struct SpriteTint* tint)
{
	if (tint->lightCastOnly && luma <= 24)
		return 0;
	if (luma < 8)
		return luma * (16 - luma);
	if (luma <= 20)
		return 64;
	return 64 + ((TINT_WHITE_CAST_WEIGHT - 64) * (luma - 20)) / 11;
}

static s32 ClampChannel(s32 channel)
{
	if (channel < 0)
		return 0;
	if (channel > 31)
		return 31;
	return channel;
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

// Relies on >> rounding negative numbers down, which GCC does
static u16 TintColour(u16 colour, const struct SpriteTint* tint)
{
	s32 red = colour & 0x1F;
	s32 green = (colour >> 5) & 0x1F;
	s32 blue = (colour >> 10) & 0x1F;
	s32 y = 77 * red + 150 * green + 29 * blue;
	s32 i = 153 * red - 70 * green - 82 * blue;
	s32 q = 54 * red - 134 * green + 80 * blue;
	s32 luma = y >> 8;
	s32 chroma = Saturation(red, green, blue);
	s32 neutrality = TINT_NEUTRAL_CHROMA - chroma;
	s32 highlightFade = (31 * 256 - y) / TINT_HIGHLIGHT_FADE;

	if (tint->pull != 0)
		PullHue(&i, &q, tint);

	i = (i * tint->saturation) / 256;
	q = (q * tint->saturation) / 256;

	if (highlightFade > 256)
		highlightFade = 256;
	else if (highlightFade < 0)
		highlightFade = 0;
	highlightFade += ((256 - highlightFade) * (chroma < TINT_HIGHLIGHT_FADE_CHROMA ? chroma : TINT_HIGHLIGHT_FADE_CHROMA)) / TINT_HIGHLIGHT_FADE_CHROMA;
	y += (((y * (tint->brightness - 256)) / 256) * highlightFade) / 256;

	if (neutrality > 0)
	{
		s32 castWeight = neutrality * CastLumaWeight(luma, tint);
		s32 towardWhite = luma - TINT_WHITE_CAST_START;
		s32 castI, castQ;

		if (towardWhite < 0)
			towardWhite = 0;
		castI = tint->castI + ((tint->whiteCastI - tint->castI) * towardWhite) / (31 - TINT_WHITE_CAST_START);
		castQ = tint->castQ + ((tint->whiteCastQ - tint->castQ) * towardWhite) / (31 - TINT_WHITE_CAST_START);
		i += (castI * castWeight) / (TINT_NEUTRAL_CHROMA * 64);
		q += (castQ * castWeight) / (TINT_NEUTRAL_CHROMA * 64);
	}

	red = ClampChannel((y + ((245 * i + 159 * q) >> 8) + 128) >> 8);
	green = ClampChannel((y - ((70 * i + 166 * q) >> 8) + 128) >> 8);
	blue = ClampChannel((y - ((283 * i - 436 * q) >> 8) + 128) >> 8);

	return (colour & 0x8000) | red | (green << 5) | (blue << 10);
}

// Callers expect compressed data, so wrap the palette as LZ77 without actually compressing it
static const u8* StoreAsLiteralLZ77(const u16* palette)
{
	const u8* src = (const u8*) palette;
	u8* dst = sTintedPalette->lz;
	u32 i, j;

	*dst++ = 0x10;
	*dst++ = PALETTE_COLOURS * sizeof(u16);
	*dst++ = 0;
	*dst++ = 0;

	for (i = 0; i < PALETTE_COLOURS * sizeof(u16) / 8; ++i)
	{
		*dst++ = 0; // Flag byte: the next 8 bytes are uncompressed
		for (j = 0; j < 8; ++j)
			*dst++ = *src++;
	}

	return sTintedPalette->lz;
}

// Only accept a single 16-colour palette, so the buffers below can't overflow
static bool8 IsPlainLZ77Palette(const u8* lzPalette)
{
	return lzPalette[0] == 0x10 && (lzPalette[1] | (lzPalette[2] << 8) | (lzPalette[3] << 16)) == PALETTE_COLOURS * sizeof(u16);
}

static const struct SpriteTint* GetSpriteTint(u16 species, u32 personality)
{
	u32 tintBits = (personality & PERSONALITY_TINT_MASK) >> PERSONALITY_TINT_SHIFT;

	// Don't tint eggs, since the colour would give away what's inside
	if (!FlagGet(FLAG_OPTIONS_SPRITE_TINTS) || species == SPECIES_NONE || species == SPECIES_EGG)
		return NULL;

	if (tintBits < TINT_UNTINTED_COUNT)
		return NULL;

	return &sSpriteTints[(tintBits - TINT_UNTINTED_COUNT) / 2];
}

static void ApplySpriteTint(u16* palette, const struct SpriteTint* tint)
{
	for (u32 i = 1; i < PALETTE_COLOURS; ++i) // Colour 0 is transparent
		palette[i] = TintColour(palette[i], tint);
}

// For uncompressed palettes, such as the following Pokemon's overworld palette
void TintPaletteByPersonality(u16* palette, u16 species, u32 personality)
{
	const struct SpriteTint* tint = GetSpriteTint(species, personality);

	if (tint != NULL)
		ApplySpriteTint(palette, tint);
}

static const u8* TryTintPalette(const u8* lzPalette, u16 species, u32 personality)
{
	u16 palette[PALETTE_COLOURS];
	const struct SpriteTint* tint = GetSpriteTint(species, personality);

	if (tint == NULL || !IsPlainLZ77Palette(lzPalette))
		return lzPalette;

	LZ77UnCompWram(lzPalette, palette);
	ApplySpriteTint(palette, tint);
	return StoreAsLiteralLZ77(palette);
}

// Hooked over vanilla GetMonSpritePalFromSpeciesAndPersonality
const u32* GetMonSpritePalFromSpeciesAndPersonality_SpriteTint(u16 species, u32 otId, u32 personality)
{
	const u32* lzPalette = DPE_GetFrontSpritePalFromSpeciesAndPersonality(species, otId, personality);

	return (const u32*) TryTintPalette((const u8*) lzPalette, species, personality);
}

// Species palette tags are the species number, plus NUM_SPECIES for shinies. Nothing else uses tags at these offsets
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
	for (i = 1; i < PALETTE_COLOURS; ++i)
	{
		if (loaded[i] != colours[i])
			return FALSE;
	}

	return TRUE;
}

// A palette won't load if one with the same tag is already loaded, so two of the same species in the trade screen
// would share one tint. Move the second palette to a spare tag so each keeps its own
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
