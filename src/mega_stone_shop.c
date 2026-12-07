#include "defines.h"
#include "../include/event_data.h"
#include "../include/item.h"
#include "../include/shop.h"
#include "../include/constants/items.h"
#include "../include/new/util.h"

/*
mega_stone_shop.c
	The Mega Stone Refiner's shop in his house (Route 11 South). He only sells starter and legendary stones.
*/

enum
{
	FOR_SALE_ALWAYS,
	FOR_SALE_ONCE_CAUGHT,
	FOR_SALE_WITH_RUSTED_DATA,
};

struct MegaStoneForSale
{
	u16 item;
	u16 species;
	u8 condition;
};

// Every stone is also filtered by the mode's regional dex, which is what limits Melmetalite to standard mode.
// Floettite, Zygarde and Magearnite aren't available anywhere; they remain in game data for people who want to hack
// them in.
static const struct MegaStoneForSale sMegaStonesForSale[] =
{
	{ITEM_VENUSAURITE_G, SPECIES_VENUSAUR, FOR_SALE_ALWAYS},
	{ITEM_CHARIZARDITE_G, SPECIES_CHARIZARD, FOR_SALE_ALWAYS},
	{ITEM_BLASTOISINITE_G, SPECIES_BLASTOISE, FOR_SALE_ALWAYS},
	{ITEM_RILLABITE, SPECIES_RILLABOOM, FOR_SALE_ALWAYS},
	{ITEM_CINDERITE, SPECIES_CINDERACE, FOR_SALE_ALWAYS},
	{ITEM_INTELLEITE, SPECIES_INTELEON, FOR_SALE_ALWAYS},
	{ITEM_MEGANIUMITE, SPECIES_MEGANIUM, FOR_SALE_ALWAYS},
	{ITEM_FERALIGITE, SPECIES_FERALIGATR, FOR_SALE_ALWAYS},
	{ITEM_EMBOARITE, SPECIES_EMBOAR, FOR_SALE_ALWAYS},
	{ITEM_CHESNAUGHTITE, SPECIES_CHESNAUGHT, FOR_SALE_ALWAYS},
	{ITEM_DELPHOXITE, SPECIES_DELPHOX, FOR_SALE_ALWAYS},
	{ITEM_GRENINJITE, SPECIES_GRENINJA, FOR_SALE_ALWAYS},
	{ITEM_MELMETALITE, SPECIES_MELMETAL, FOR_SALE_WITH_RUSTED_DATA},
	{ITEM_HEATRANITE, SPECIES_HEATRAN, FOR_SALE_ONCE_CAUGHT},
	{ITEM_DARKRANITE, SPECIES_DARKRAI, FOR_SALE_ONCE_CAUGHT},
	{ITEM_ZERAORITE, SPECIES_ZERAORA, FOR_SALE_ONCE_CAUGHT},
};

// The list must outlive this call (the mart reads it while open), and a written-to file static would link into ROM.
// gEnemyParty is free outside battle; DexNav, its one overworld user, only touches slot 0.
#define sMartList ((u16*) &gEnemyParty[PARTY_SIZE - 1])
_Static_assert((NELEMS(sMegaStonesForSale) + 1) * sizeof(u16) <= sizeof(struct Pokemon), "Mega Stone list overflows its buffer");

static bool8 IsMegaStoneForSale(const struct MegaStoneForSale* stone, bool8 divergent)
{
	if (!IsSpeciesInRegionalDex(stone->species, divergent))
		return FALSE;

	switch (stone->condition)
	{
		case FOR_SALE_ONCE_CAUGHT:
			return GetSetPokedexFlag(SpeciesToNationalPokedexNum(stone->species), FLAG_GET_CAUGHT);
		case FOR_SALE_WITH_RUSTED_DATA:
			return CheckBagHasItem(ITEM_RUSTED_DATA, 1);
		default:
			return TRUE;
	}
}

void OpenRefinerMegaStoneShop(void)
{
	bool8 divergent = FlagGet(FLAG_DIVERGENT_WILD_ENCOUNTERS);
	u32 i, count = 0;

	for (i = 0; i < NELEMS(sMegaStonesForSale); ++i)
	{
		if (IsMegaStoneForSale(&sMegaStonesForSale[i], divergent))
			sMartList[count++] = sMegaStonesForSale[i].item;
	}

	sMartList[count] = ITEM_NONE;
	CreatePokemartMenu(sMartList);
}
