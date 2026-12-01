#include "defines.h"
#include "../include/event_data.h"
#include "../include/shop.h"
#include "../include/constants/items.h"
#include "../include/new/util.h"

/*
mega_stone_shop.c
	The Legends Z-A Mega Stone shop in the Mega Stone Refiner's house (Route 11 South).
	Stones for legendaries the player hasn't caught are hidden.
*/

struct MegaStoneForSale
{
	u16 item;
	u16 species;
	bool8 mustBeCaught;
};

// Floettite, Zygarde and Magearnite are left out on purpose; they aren't available.
// They remain in game data and are functional for people who want to hack them in.
static const struct MegaStoneForSale sZAMegaStones[] =
{
	{ITEM_CLEFABLITE, SPECIES_CLEFABLE, FALSE},
	{ITEM_VICTREEBELITE, SPECIES_VICTREEBEL, FALSE},
	{ITEM_STARMINITE, SPECIES_STARMIE, FALSE},
	{ITEM_DRAGONINITE, SPECIES_DRAGONITE, FALSE},
	{ITEM_MEGANIUMITE, SPECIES_MEGANIUM, FALSE},
	{ITEM_FERALIGITE, SPECIES_FERALIGATR, FALSE},
	{ITEM_SKARMORITE, SPECIES_SKARMORY, FALSE},
	{ITEM_FROSLASSITE, SPECIES_FROSLASS, FALSE},
	{ITEM_EMBOARITE, SPECIES_EMBOAR, FALSE},
	{ITEM_EXCADRITE, SPECIES_EXCADRILL, FALSE},
	{ITEM_SCOLIPITE, SPECIES_SCOLIPEDE, FALSE},
	{ITEM_SCRAFTINITE, SPECIES_SCRAFTY, FALSE},
	{ITEM_EELEKTROSSITE, SPECIES_EELEKTROSS, FALSE},
	{ITEM_CHANDELURITE, SPECIES_CHANDELURE, FALSE},
	{ITEM_CHESNAUGHTITE, SPECIES_CHESNAUGHT, FALSE},
	{ITEM_DELPHOXITE, SPECIES_DELPHOX, FALSE},
	{ITEM_GRENINJITE, SPECIES_GRENINJA, FALSE},
	{ITEM_PYROARITE, SPECIES_PYROAR, FALSE},
	{ITEM_MALAMARITE, SPECIES_MALAMAR, FALSE},
	{ITEM_DRAGALGITE, SPECIES_DRAGALGE, FALSE},
	{ITEM_HAWLUCHANITE, SPECIES_HAWLUCHA, FALSE},
	{ITEM_BARBARACITE, SPECIES_BARBARACLE, FALSE},
	{ITEM_DRAMPANITE, SPECIES_DRAMPA, FALSE},
	{ITEM_FALINKSITE, SPECIES_FALINKS, FALSE},
	{ITEM_HEATRANITE, SPECIES_HEATRAN, TRUE},
	{ITEM_DARKRANITE, SPECIES_DARKRAI, TRUE},
	{ITEM_ZERAORITE, SPECIES_ZERAORA, TRUE},
	{ITEM_RAICHUNITE_X, SPECIES_RAICHU, FALSE},
	{ITEM_RAICHUNITE_Y, SPECIES_RAICHU, FALSE},
	{ITEM_CHIMECHITE, SPECIES_CHIMECHO, FALSE},
	{ITEM_ABSOLITE_Z, SPECIES_ABSOL, FALSE},
	{ITEM_STARAPTITE, SPECIES_STARAPTOR, FALSE},
	{ITEM_GARCHOMPITE_Z, SPECIES_GARCHOMP, FALSE},
	{ITEM_LUCARIONITE_Z, SPECIES_LUCARIO, FALSE},
	{ITEM_GOLURKITE, SPECIES_GOLURK, FALSE},
	{ITEM_MEOWSTICITE, SPECIES_MEOWSTIC, FALSE},
	{ITEM_CRABOMINITE, SPECIES_CRABOMINABLE, FALSE},
	{ITEM_GOLISOPITE, SPECIES_GOLISOPOD, FALSE},
};

// The list must outlive this call (the mart reads it while open), and a written-to file static would link into ROM.
// gEnemyParty is free outside battle; DexNav, its one overworld user, only touches slot 0.
#define sMartList ((u16*) &gEnemyParty[PARTY_SIZE - 1])
_Static_assert((NELEMS(sZAMegaStones) + 1) * sizeof(u16) <= sizeof(struct Pokemon), "Mega Stone list overflows its buffer");

// Membership means "listed in the mode's regional dex", so an obtainable species left out of the dex (as Persian
// and Kleavor are) would have its stone hidden. None of the species above are like that.
void OpenRefinerMegaStoneShop(void)
{
	bool8 divergent = FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS);
	u32 i, count = 0;

	for (i = 0; i < NELEMS(sZAMegaStones); ++i)
	{
		const struct MegaStoneForSale* stone = &sZAMegaStones[i];

		if (!IsSpeciesInRegionalDex(stone->species, divergent))
			continue;

		if (stone->mustBeCaught && !GetSetPokedexFlag(SpeciesToNationalPokedexNum(stone->species), FLAG_GET_CAUGHT))
			continue;

		sMartList[count++] = stone->item;
	}

	sMartList[count] = ITEM_NONE;
	CreatePokemartMenu(sMartList);
}
