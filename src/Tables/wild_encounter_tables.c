#include "../config.h"
#include "../../include/global.h"
#include "../../include/constants/maps.h"
#include "../../include/wild_encounter.h"
#include "../../include/constants/region_map_sections.h"
#include "../../include/constants/species.h"

/*
wild_encounter_tables.c
	day/night and/or regular map wild encounter species

tables to edit:
	gWildMonHeaders (daytime / fallback)
	gWildMonMorningHeaders
	gWildMonEveningHeaders
	gWildMonNightHeaders
	gSwarmTable

*/

const struct WildPokemon gVarisiForest_LandMonsNight[] =
{
	{3, 6, SPECIES_BLIPBUG},
	{3, 6, SPECIES_HOOTHOOT},
	{3, 7, SPECIES_MORELULL},
	{2, 6, SPECIES_PICHU},
	{3, 6, SPECIES_BUNEARY},
	{3, 7, SPECIES_SHROOMISH},
	{3, 7, SPECIES_BUDEW},
	{4, 7, SPECIES_BONSLY},
	{3, 6, SPECIES_VENIPEDE},
	{3, 7, SPECIES_VENIPEDE},
	{4, 6, SPECIES_SLAKOTH},
	{4, 7, SPECIES_SLAKOTH},
};

const struct WildPokemon gRubarrDesert_LandMonsNight[] =
{
	{8, 10, SPECIES_CACNEA},
	{8, 10, SPECIES_VULLABY},
	{8, 11, SPECIES_TRAPINCH},
	{9, 11, SPECIES_SANDILE},
	{8, 11, SPECIES_VULLABY},
	{10, 12, SPECIES_CASTFORM},
	{9, 12, SPECIES_TRAPINCH},
	{8, 12, SPECIES_SANDILE},
	{9, 11, SPECIES_VULLABY},
	{10, 13, SPECIES_HIPPOPOTAS},
	{11, 13, SPECIES_MANDIBUZZ}, 
	{10, 13, SPECIES_MANDIBUZZ}
};

const struct WildPokemon gHeleoRanch_LandMonsNight[] =
{
	{15, 18, SPECIES_LILLIPUP},
	{15, 18, SPECIES_SKIDDO},
	{16, 19, SPECIES_EEVEE},
	{16, 18, SPECIES_HERDIER},
	{16, 18, SPECIES_RIOLU},
	{16, 18, SPECIES_PIKACHU},
	{15, 17, SPECIES_ROCKRUFF},
	{13, 16, SPECIES_TOGEPI},
	{15, 18, SPECIES_TOGEPI},
	{15, 18, SPECIES_CUTIEFLY},
	{16, 19, SPECIES_HAPPINY}, 
	{15, 18, SPECIES_HAPPINY}
};

const struct WildPokemon gForgottenManseExterior_LandMonsNight[] =
{
	{19, 23, SPECIES_YAMASK},
	{19, 23, SPECIES_PHANTUMP},
	{19, 23, SPECIES_DUSKULL},
	{20, 24, SPECIES_DUSKULL},
	{19, 25, SPECIES_DUSKULL},
	{19, 24, SPECIES_RATTATA_A},
	{20, 24, SPECIES_YAMASK},
	{20, 24, SPECIES_PHANTUMP},
	{20, 24, SPECIES_RATTATA_A},
	{20, 23, SPECIES_SHEDINJA},
	{20, 25, SPECIES_RATTATA_A}, 
	{20, 24, SPECIES_SHEDINJA}
};

const struct WildPokemon gDaimynCity_LandMonsNight[] =
{
	{25, 27, SPECIES_YAMPER},
	{24, 28, SPECIES_GRUBBIN},
	{25, 28, SPECIES_BOLTUND},
	{24, 27, SPECIES_CHARJABUG},
	{25, 28, SPECIES_GRIMER_A},
	{25, 28, SPECIES_GURDURR},
	{24, 27, SPECIES_KOFFING_G},
	{25, 28, SPECIES_KOFFING_G},
	{24, 27, SPECIES_MIMIKYU},
	{25, 28, SPECIES_MIMIKYU},
	{24, 28, SPECIES_MIMIKYU}, 
	{25, 28, SPECIES_MIMIKYU}
};

const struct WildPokemon gRoute10Cave_LandMonsNight[] =
{
	{25, 28, SPECIES_ZUBAT},
	{26, 29, SPECIES_ZUBAT},
	{26, 29, SPECIES_ROCKRUFF},
	{26, 29, SPECIES_ROCKRUFF},
	{26, 29, SPECIES_ROCKRUFF},
	{25, 28, SPECIES_GOLBAT},
	{25, 28, SPECIES_LYCANROC_N},
	{25, 28, SPECIES_GOLBAT},
	{26, 29, SPECIES_GOLBAT},
	{25, 28, SPECIES_LYCANROC_N},
	{25, 28, SPECIES_LYCANROC_N},
	{26, 29, SPECIES_GOLBAT}
};

const struct WildPokemon gRoute11North_LandMonsNight[] =
{
	{31, 34, SPECIES_STUNFISK_G},
	{30, 33, SPECIES_WHIRLIPEDE},
	{29, 33, SPECIES_TIMBURR},
	{32, 33, SPECIES_PHANTUMP},
	{29, 33, SPECIES_FLOETTE_WHITE},
	{30, 33, SPECIES_THIEVUL},
	{29, 33, SPECIES_GURDURR},
	{30, 33, SPECIES_GURDURR},
	{29, 32, SPECIES_PHANTUMP},
	{30, 32, SPECIES_STUNFISK_G},
	{30, 33, SPECIES_PHANTUMP}, 
	{29, 32, SPECIES_STUNFISK_G}
};

const struct WildPokemon gPeradonForest_LandMonsNight[] =
{
	{34, 36, SPECIES_JOLTIK},
	{34, 37, SPECIES_PHANTUMP},
	{34, 35, SPECIES_SHIINOTIC},
	{34, 36, SPECIES_VIGOROTH},
	{34, 37, SPECIES_MANKEY},
	{35, 37, SPECIES_TRUMBEAK},
	{34, 36, SPECIES_SUDOWOODO},
	{34, 36, SPECIES_LOPUNNY},
	{34, 37, SPECIES_NOCTOWL},
	{35, 37, SPECIES_HERACROSS},
	{35, 37, SPECIES_NOCTOWL}, 
	{34, 36, SPECIES_HERACROSS}
};

const struct WildPokemon gLakeLaplaz_LandMonsNight[] =
{
	{36, 40, SPECIES_MORELULL},
	{37, 41, SPECIES_DOTTLER},
	{36, 40, SPECIES_ZORUA},
	{35, 39, SPECIES_MORPEKO},
	{36, 39, SPECIES_MISDREAVUS},
	{36, 40, SPECIES_YAMASK},
	{37, 40, SPECIES_ZORUA},
	{37, 40, SPECIES_SHIINOTIC},
	{36, 41, SPECIES_ZOROARK},
	{35, 40, SPECIES_ZOROARK},
	{36, 40, SPECIES_CHANSEY}, 
	{36, 41, SPECIES_CHANSEY}
};

const struct WildPokemon gRoute12West_LandMonsNight[] =
{
	{39, 41, SPECIES_DARUMAKA_G},
	{39, 41, SPECIES_CUBCHOO},
	{40, 43, SPECIES_DELIBIRD},
	{40, 42, SPECIES_AMAURA},
	{40, 43, SPECIES_STONJOURNER},
	{40, 42, SPECIES_CASTFORM},
	{41, 43, SPECIES_FROSLASS},
	{41, 43, SPECIES_FROSMOTH},
	{39, 42, SPECIES_BEARTIC},
	{39, 42, SPECIES_DARMANITAN_G},
	{39, 43, SPECIES_BEARTIC}, 
	{39, 43, SPECIES_DARMANITAN_G}
};

const struct WildPokemon gCalicinBay_LandMonsNight[] =
{
	{40, 42, SPECIES_SNEASEL},
	{40, 42, SPECIES_BERGMITE},
	{41, 44, SPECIES_AMAURA},
	{41, 43, SPECIES_CRABOMINABLE},
	{41, 44, SPECIES_SNOM},
	{41, 43, SPECIES_CORVISQUIRE},
	{42, 43, SPECIES_AVALUGG},
	{42, 44, SPECIES_WEAVILE},
	{42, 44, SPECIES_AURORUS},
	{42, 44, SPECIES_MAMOSWINE},
	{42, 44, SPECIES_AURORUS}, 
	{42, 44, SPECIES_MAMOSWINE}
};

const struct WildPokemon gRoute21AndSecretTrail_LandMonsNight[] = 
{
	{47, 50, SPECIES_FALINKS},
	{48, 51, SPECIES_PRIMEAPE},
	{47, 50, SPECIES_GOGOAT},
	{48, 51, SPECIES_GOGOAT},
	{47, 50, SPECIES_MINIOR_SHIELD},
	{48, 51, SPECIES_VIBRAVA},
	{48, 51, SPECIES_PRIMEAPE},
	{47, 50, SPECIES_FALINKS},
	{48, 51, SPECIES_VIBRAVA},
	{49, 52, SPECIES_MANDIBUZZ},
	{48, 51, SPECIES_VIBRAVA},
	{49, 52, SPECIES_MANDIBUZZ}
};

const struct WildPokemon gRoute24_LandMonsNight[] =
{
	{53, 56, SPECIES_GRIMER_A},
	{53, 56, SPECIES_PAWNIARD},
	{54, 57, SPECIES_STOUTLAND},
	{54, 57, SPECIES_SUDOWOODO},
	{54, 58, SPECIES_MUK_A},
	{54, 57, SPECIES_CORVIKNIGHT},
	{53, 56, SPECIES_MIMIKYU},
	{54, 57, SPECIES_MIMIKYU},
	{54, 57, SPECIES_LYCANROC_N},
	{54, 58, SPECIES_MANDIBUZZ},
	{54, 58, SPECIES_CONKELDURR}, 
	{54, 58, SPECIES_MANDIBUZZ}
};

const struct WildPokemon gUteyanRuins_LandMonsNight[] =
{
	{53, 56, SPECIES_ELGYEM},
	{53, 56, SPECIES_DOTTLER},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_BEHEEYEM},
	{54, 58, SPECIES_MISDREAVUS},
	{54, 57, SPECIES_MISDREAVUS},
	{53, 56, SPECIES_ORBEETLE},
	{54, 57, SPECIES_ORBEETLE},
	{54, 57, SPECIES_DUSCLOPS},
	{54, 58, SPECIES_DUSCLOPS},
	{54, 58, SPECIES_MISMAGIUS}, 
	{54, 58, SPECIES_MISMAGIUS}
};

const struct WildPokemon gVictoryRoad_LandMonsNight[] =
{
	{54, 57, SPECIES_MIENSHAO},
	{54, 57, SPECIES_SKARMORY},
	{55, 58, SPECIES_WEEZING_G},
	{55, 58, SPECIES_MANDIBUZZ},
	{55, 59, SPECIES_MORPEKO},
	{55, 58, SPECIES_PRIMEAPE},
	{54, 57, SPECIES_MANDIBUZZ},
	{55, 58, SPECIES_CRABOMINABLE},
	{55, 58, SPECIES_KOMMO_O},
	{55, 59, SPECIES_TREVENANT},
	{55, 59, SPECIES_KOMMO_O}, 
	{55, 59, SPECIES_TREVENANT}
};

// Starter pairs take the reverse of their gWildMonHeaders day rates, so each pair averages ~25% across the day
const struct WildPokemon gProfessorsConservatory_Grass_LandMonsEveningNight[] =
{
	{5, 5, SPECIES_SNIVY},
	{5, 5, SPECIES_ROWLET},
	{5, 5, SPECIES_BULBASAUR},
	{5, 5, SPECIES_CHIKORITA},
	{5, 5, SPECIES_CHESPIN},
	{5, 5, SPECIES_GROOKEY},
	{5, 5, SPECIES_BULBASAUR},
	{5, 5, SPECIES_CHIKORITA},
	{5, 5, SPECIES_TREECKO},
	{5, 5, SPECIES_TURTWIG},
	{5, 5, SPECIES_TREECKO},
	{5, 5, SPECIES_TURTWIG},
};

const struct WildPokemon gProfessorsConservatory_Fire_LandMonsEveningNight[] =
{
	{5, 5, SPECIES_CYNDAQUIL},
	{5, 5, SPECIES_TEPIG},
	{5, 5, SPECIES_CHIMCHAR},
	{5, 5, SPECIES_LITTEN},
	{5, 5, SPECIES_TORCHIC},
	{5, 5, SPECIES_FENNEKIN},
	{5, 5, SPECIES_CHIMCHAR},
	{5, 5, SPECIES_LITTEN},
	{5, 5, SPECIES_CHARMANDER},
	{5, 5, SPECIES_SCORBUNNY},
	{5, 5, SPECIES_CHARMANDER},
	{5, 5, SPECIES_SCORBUNNY},
};

const struct WildPokemon gProfessorsConservatory_Water_LandMonsEveningNight[] =
{
	{5, 5, SPECIES_POPPLIO},
	{5, 5, SPECIES_SQUIRTLE},
	{5, 5, SPECIES_TOTODILE},
	{5, 5, SPECIES_MUDKIP},
	{5, 5, SPECIES_SOBBLE},
	{5, 5, SPECIES_FROAKIE},
	{5, 5, SPECIES_TOTODILE},
	{5, 5, SPECIES_MUDKIP},
	{5, 5, SPECIES_PIPLUP},
	{5, 5, SPECIES_OSHAWOTT},
	{5, 5, SPECIES_PIPLUP},
	{5, 5, SPECIES_OSHAWOTT},
};

const struct WildPokemonInfo gVarisiForest_LandMonsNightInfo = {14, gVarisiForest_LandMonsNight};
const struct WildPokemonInfo gRubarrDesert_LandMonsNightInfo = {21, gRubarrDesert_LandMonsNight};
const struct WildPokemonInfo gHeleoRanch_LandMonsNightInfo = {21, gHeleoRanch_LandMonsNight};
const struct WildPokemonInfo gForgottenManseExterior_LandMonsNightInfo = {21, gForgottenManseExterior_LandMonsNight};
const struct WildPokemonInfo gDaimynCity_LandMonsNightInfo = {21, gDaimynCity_LandMonsNight};
const struct WildPokemonInfo gRoute10Cave_LandMonsNightInfo = {5, gRoute10Cave_LandMonsNight};
const struct WildPokemonInfo gRoute11North_LandMonsNightInfo = {21, gRoute11North_LandMonsNight};
const struct WildPokemonInfo gPeradonForest_LandMonsNightInfo = {14, gPeradonForest_LandMonsNight};
const struct WildPokemonInfo gLakeLaplaz_LandMonsNightInfo = {21, gLakeLaplaz_LandMonsNight};
const struct WildPokemonInfo gRoute12West_LandMonsNightInfo = {21, gRoute12West_LandMonsNight};
const struct WildPokemonInfo gCalicinBay_LandMonsNightInfo = {21, gCalicinBay_LandMonsNight};
const struct WildPokemonInfo gRoute21AndSecretTrail_LandMonsNightInfo = {21, gRoute21AndSecretTrail_LandMonsNight};
const struct WildPokemonInfo gRoute24_LandMonsNightInfo = {21, gRoute24_LandMonsNight};
const struct WildPokemonInfo gUteyanRuins_LandMonsNightInfo = {21, gUteyanRuins_LandMonsNight};
const struct WildPokemonInfo gVictoryRoad_LandMonsNightInfo = {21, gVictoryRoad_LandMonsNight};
const struct WildPokemonInfo gProfessorsConservatory_Grass_LandMonsEveningNightInfo = {21, gProfessorsConservatory_Grass_LandMonsEveningNight};
const struct WildPokemonInfo gProfessorsConservatory_Fire_LandMonsEveningNightInfo = {21, gProfessorsConservatory_Fire_LandMonsEveningNight};
const struct WildPokemonInfo gProfessorsConservatory_Water_LandMonsEveningNightInfo = {21, gProfessorsConservatory_Water_LandMonsEveningNight};

const struct WildPokemonHeader gWildMonMorningHeaders[] =
{
	{
		.mapGroup = 0xFF,
		.mapNum = 0xFF,
		.landMonsInfo = NULL,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	}
};

const struct WildPokemonHeader gWildMonEveningHeaders[] =
{
	// Null entries will keep regular encounters defined in gWildMonHeaders
	{
		.mapGroup = MAP_GROUP(VARISI_FOREST),
		.mapNum = MAP_NUM(VARISI_FOREST),
		.landMonsInfo = &gVarisiForest_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(RUBARR_DESERT),
		.mapNum = MAP_NUM(RUBARR_DESERT),
		.landMonsInfo = &gRubarrDesert_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(HELEO_RANCH_EXTERIOR),
		.mapNum = MAP_NUM(HELEO_RANCH_EXTERIOR),
		.landMonsInfo = &gHeleoRanch_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_EXTERIOR),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_EXTERIOR),
		.landMonsInfo = &gForgottenManseExterior_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(DAIMYN_CITY),
		.mapNum = MAP_NUM(DAIMYN_CITY),
		.landMonsInfo = &gDaimynCity_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE10_CAVE),
		.mapNum = MAP_NUM(ROUTE10_CAVE),
		.landMonsInfo = &gRoute10Cave_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_11_NORTH),
		.mapNum = MAP_NUM(ROUTE_11_NORTH),
		.landMonsInfo = &gRoute11North_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PERADON_FOREST_NORTH),
		.mapNum = MAP_NUM(PERADON_FOREST_NORTH),
		.landMonsInfo = &gPeradonForest_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PERADON_FOREST_SOUTH),
		.mapNum = MAP_NUM(PERADON_FOREST_SOUTH),
		.landMonsInfo = &gPeradonForest_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(LAKE_LAPLAZ),
		.mapNum = MAP_NUM(LAKE_LAPLAZ),
		.landMonsInfo = &gLakeLaplaz_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_12_WEST),
		.mapNum = MAP_NUM(ROUTE_12_WEST),
		.landMonsInfo = &gRoute12West_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CALICIN_BAY),
		.mapNum = MAP_NUM(CALICIN_BAY),
		.landMonsInfo = &gCalicinBay_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_21),
		.mapNum = MAP_NUM(ROUTE_21),
		.landMonsInfo = &gRoute21AndSecretTrail_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(SECRET_PATH),
		.mapNum = MAP_NUM(SECRET_PATH),
		.landMonsInfo = &gRoute21AndSecretTrail_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_24),
		.mapNum = MAP_NUM(ROUTE_24),
		.landMonsInfo = &gRoute24_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_OVERWORLD),
		.mapNum = MAP_NUM(UTEYAN_RUINS_OVERWORLD),
		.landMonsInfo = &gUteyanRuins_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_OUTSIDE),
		.mapNum = MAP_NUM(VICTORY_ROAD_OUTSIDE),
		.landMonsInfo = &gVictoryRoad_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_GRASS_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_GRASS_AREA),
		.landMonsInfo = &gProfessorsConservatory_Grass_LandMonsEveningNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_FIRE_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_FIRE_AREA),
		.landMonsInfo = &gProfessorsConservatory_Fire_LandMonsEveningNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_WATER_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_WATER_AREA),
		.landMonsInfo = &gProfessorsConservatory_Water_LandMonsEveningNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = 0xFF,
		.mapNum = 0xFF,
		.landMonsInfo = NULL,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	}
};

const struct WildPokemonHeader gWildMonNightHeaders[] =
{
	{
		.mapGroup = MAP_GROUP(VARISI_FOREST),
		.mapNum = MAP_NUM(VARISI_FOREST),
		.landMonsInfo = &gVarisiForest_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(RUBARR_DESERT),
		.mapNum = MAP_NUM(RUBARR_DESERT),
		.landMonsInfo = &gRubarrDesert_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(HELEO_RANCH_EXTERIOR),
		.mapNum = MAP_NUM(HELEO_RANCH_EXTERIOR),
		.landMonsInfo = &gHeleoRanch_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_EXTERIOR),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_EXTERIOR),
		.landMonsInfo = &gForgottenManseExterior_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(DAIMYN_CITY),
		.mapNum = MAP_NUM(DAIMYN_CITY),
		.landMonsInfo = &gDaimynCity_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE10_CAVE),
		.mapNum = MAP_NUM(ROUTE10_CAVE),
		.landMonsInfo = &gRoute10Cave_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_11_NORTH),
		.mapNum = MAP_NUM(ROUTE_11_NORTH),
		.landMonsInfo = &gRoute11North_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PERADON_FOREST_NORTH),
		.mapNum = MAP_NUM(PERADON_FOREST_NORTH),
		.landMonsInfo = &gPeradonForest_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PERADON_FOREST_SOUTH),
		.mapNum = MAP_NUM(PERADON_FOREST_SOUTH),
		.landMonsInfo = &gPeradonForest_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(LAKE_LAPLAZ),
		.mapNum = MAP_NUM(LAKE_LAPLAZ),
		.landMonsInfo = &gLakeLaplaz_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_12_WEST),
		.mapNum = MAP_NUM(ROUTE_12_WEST),
		.landMonsInfo = &gRoute12West_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CALICIN_BAY),
		.mapNum = MAP_NUM(CALICIN_BAY),
		.landMonsInfo = &gCalicinBay_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_21),
		.mapNum = MAP_NUM(ROUTE_21),
		.landMonsInfo = &gRoute21AndSecretTrail_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(SECRET_PATH),
		.mapNum = MAP_NUM(SECRET_PATH),
		.landMonsInfo = &gRoute21AndSecretTrail_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_24),
		.mapNum = MAP_NUM(ROUTE_24),
		.landMonsInfo = &gRoute24_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_OVERWORLD),
		.mapNum = MAP_NUM(UTEYAN_RUINS_OVERWORLD),
		.landMonsInfo = &gUteyanRuins_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_OUTSIDE),
		.mapNum = MAP_NUM(VICTORY_ROAD_OUTSIDE),
		.landMonsInfo = &gVictoryRoad_LandMonsNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_GRASS_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_GRASS_AREA),
		.landMonsInfo = &gProfessorsConservatory_Grass_LandMonsEveningNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_FIRE_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_FIRE_AREA),
		.landMonsInfo = &gProfessorsConservatory_Fire_LandMonsEveningNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_WATER_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_WATER_AREA),
		.landMonsInfo = &gProfessorsConservatory_Water_LandMonsEveningNightInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = 0xFF,
		.mapNum = 0xFF,
		.landMonsInfo = NULL,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	}
};

const struct WildPokemon gVarisiForest_LandMons[] =
{
	{3, 6, SPECIES_BLIPBUG},
	{3, 6, SPECIES_PIKIPEK},
	{3, 7, SPECIES_MORELULL},
	{2, 6, SPECIES_PICHU},
	{3, 6, SPECIES_BUNEARY},
	{3, 7, SPECIES_SHROOMISH},
	{3, 7, SPECIES_BUDEW},
	{4, 7, SPECIES_BONSLY},
	{3, 6, SPECIES_VENIPEDE},
	{3, 7, SPECIES_VENIPEDE},
	{4, 6, SPECIES_SLAKOTH},
	{4, 7, SPECIES_SLAKOTH},
};

const struct WildPokemon gRubarrDesert_LandMons[] =
{
	{7, 9, SPECIES_CACNEA},
	{7, 9, SPECIES_HELIOPTILE},
	{7, 10, SPECIES_TRAPINCH},
	{8, 10, SPECIES_SANDILE},
	{7, 10, SPECIES_HELIOPTILE},
	{9, 11, SPECIES_CASTFORM},
	{8, 11, SPECIES_TRAPINCH},
	{7, 11, SPECIES_SANDILE},
	{8, 10, SPECIES_HELIOPTILE},
	{9, 12, SPECIES_HIPPOPOTAS},
	{10, 12, SPECIES_HELIOLISK},
	{9, 12, SPECIES_HELIOLISK},
};

const struct WildPokemon gRubarrDesert_WaterMons[] =
{
	{15, 25, SPECIES_HIPPOPOTAS},
	{25, 30, SPECIES_HIPPOWDON},
	{20, 25, SPECIES_HIPPOPOTAS},
	{20, 30, SPECIES_HIPPOPOTAS},
	{23, 27, SPECIES_HIPPOPOTAS},
};

const struct WildPokemon gRubarrDesert_FishingMons[] =
{
	{3, 7, SPECIES_MAGIKARP},
	{4, 8, SPECIES_CORPHISH},
	{20, 25, SPECIES_CORPHISH},
	{20, 25, SPECIES_MAGIKARP},
	{19, 26, SPECIES_MAGIKARP},
	{35, 40, SPECIES_CRAWDAUNT},
	{33, 41, SPECIES_CRAWDAUNT},
	{35, 40, SPECIES_CORPHISH},
	{36, 42, SPECIES_CORPHISH},
	{38, 44, SPECIES_CRAWDAUNT},
};

const struct WildPokemon gRubarrDesertB1f_LandMons[] =
{
	{49, 54, SPECIES_GOLBAT},
	{49, 54, SPECIES_TRAPINCH},
	{50, 55, SPECIES_KROKOROK},
	{50, 55, SPECIES_GOLBAT},
	{50, 55, SPECIES_NOIBAT},
	{49, 54, SPECIES_EXCADRILL},
	{49, 54, SPECIES_VIBRAVA},
	{49, 54, SPECIES_FLYGON},
	{50, 56, SPECIES_KROOKODILE},
	{50, 56, SPECIES_VIBRAVA},
	{50, 56, SPECIES_NOIBAT},
	{50, 56, SPECIES_KROOKODILE},
};

const struct WildPokemon gRubarrDesertB1f_RockMons[] =
{
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_CARKOL},
	{50, 55, SPECIES_SHUCKLE},
	{50, 55, SPECIES_COALOSSAL},
	{50, 55, SPECIES_GIGALITH},
};

const struct WildPokemon gRubarrDesertConnectingRooms_LandMons[] =
{
	{21, 23, SPECIES_ZUBAT},
	{20, 23, SPECIES_TRAPINCH},
	{22, 25, SPECIES_SANDILE},
	{21, 23, SPECIES_ZUBAT},
	{20, 24, SPECIES_SANDILE},
	{21, 25, SPECIES_TRAPINCH},
	{22, 25, SPECIES_TRAPINCH},
	{19, 23, SPECIES_SANDILE},
	{22, 24, SPECIES_GOLBAT},
	{20, 24, SPECIES_SANDILE},
	{22, 25, SPECIES_GOLBAT},
	{23, 26, SPECIES_TRAPINCH},
};

const struct WildPokemon gRubarrDesertConnectingRooms_RockMons[] =
{
	{25, 35, SPECIES_BOLDORE},
	{23, 35, SPECIES_CARKOL},
	{27, 37, SPECIES_BOLDORE},
	{30, 37, SPECIES_CARBINK},
	{33, 38, SPECIES_BOLDORE},
};

const struct WildPokemon gTormaCaveB1f_LandMons[] =
{
	{9, 13, SPECIES_DRILBUR},
	{10, 12, SPECIES_KLINK},
	{11, 14, SPECIES_ZUBAT},
	{8, 13, SPECIES_CARBINK},
	{9, 14, SPECIES_MAWILE},
	{10, 13, SPECIES_SABLEYE},
	{11, 14, SPECIES_MAWILE},
	{9, 14, SPECIES_SABLEYE},
	{10, 12, SPECIES_GIBLE},
	{9, 13, SPECIES_TYRUNT},
	{11, 14, SPECIES_NOIBAT},
	{12, 13, SPECIES_NOIBAT},
};

const struct WildPokemon gTormaCaveB1f_WaterMons[] =
{
	{15, 25, SPECIES_SLOWPOKE},
	{25, 30, SPECIES_SHELLOS_EAST},
	{20, 25, SPECIES_SHELLOS_EAST},
	{20, 30, SPECIES_SLOWPOKE},
	{23, 27, SPECIES_SLOWPOKE},
};

const struct WildPokemon gTormaCaveB1f_RockMons[] =
{
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_ROLYCOLY},
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_CARBINK},
	{10, 15, SPECIES_CARBINK},
};

const struct WildPokemon gTormaCaveB1f_FishingMons[] =
{
	{3, 7, SPECIES_MAGIKARP},
	{4, 8, SPECIES_HORSEA},
	{20, 25, SPECIES_HORSEA},
	{20, 25, SPECIES_MAGIKARP},
	{19, 26, SPECIES_MAGIKARP},
	{35, 40, SPECIES_SEADRA},
	{33, 41, SPECIES_SEADRA},
	{35, 40, SPECIES_HORSEA},
	{36, 42, SPECIES_HORSEA},
	{38, 44, SPECIES_SEADRA},
};

const struct WildPokemon gLakeLaplaz_LandMons[] =
{
	{36, 40, SPECIES_FOONGUS},
	{37, 41, SPECIES_DOTTLER},
	{36, 40, SPECIES_ZORUA},
	{35, 39, SPECIES_MORPEKO},
	{36, 39, SPECIES_COTTONEE},
	{36, 40, SPECIES_YAMASK},
	{37, 40, SPECIES_ZORUA},
	{37, 40, SPECIES_AMOONGUSS},
	{36, 41, SPECIES_ZOROARK},
	{35, 40, SPECIES_ZOROARK},
	{36, 40, SPECIES_CHANSEY},
	{36, 41, SPECIES_CHANSEY},
};

const struct WildPokemon gLakeLaplaz_WaterMons[] =
{
	{40, 45, SPECIES_CHINCHOU},
	{40, 45, SPECIES_HORSEA},
	{40, 45, SPECIES_LANTURN},
	{40, 45, SPECIES_LANTURN},
	{40, 45, SPECIES_LANTURN},
};

const struct WildPokemon gLakeLaplaz_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_HORSEA},
	{25, 35, SPECIES_CORSOLA_G},
	{25, 35, SPECIES_HORSEA},
	{25, 35, SPECIES_HORSEA},
	{45, 48, SPECIES_CORSOLA_G},
	{46, 50, SPECIES_GYARADOS},
	{45, 49, SPECIES_MAGIKARP},
	{45, 48, SPECIES_SEADRA},
	{47, 53, SPECIES_CURSOLA},
};

const struct WildPokemon gPeradonForestNorth_LandMons[] =
{
	{34, 36, SPECIES_JOLTIK},
	{34, 37, SPECIES_FOONGUS},
	{34, 35, SPECIES_FERROSEED},
	{34, 36, SPECIES_VIGOROTH},
	{34, 37, SPECIES_MANKEY},
	{35, 37, SPECIES_TRUMBEAK},
	{34, 36, SPECIES_SUDOWOODO},
	{34, 36, SPECIES_LOPUNNY},
	{34, 37, SPECIES_CORVISQUIRE},
	{35, 37, SPECIES_HERACROSS},
	{35, 37, SPECIES_CORVISQUIRE},
	{34, 36, SPECIES_HERACROSS},
};

const struct WildPokemon gPeradonForestNorth_WaterMons[] =
{
	{30, 35, SPECIES_MAGIKARP},
	{30, 35, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
};

const struct WildPokemon gPeradonForestNorth_FishingMons[] =
{
	{30, 35, SPECIES_MAGIKARP},
	{30, 35, SPECIES_CORPHISH},
	{33, 37, SPECIES_MAGIKARP},
	{33, 37, SPECIES_CORPHISH},
	{33, 37, SPECIES_CORPHISH},
	{40, 45, SPECIES_CORPHISH},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_MAGIKARP},
	{40, 45, SPECIES_MAGIKARP},
};

const struct WildPokemon gPeradonForestSouth_LandMons[] =
{
	{34, 36, SPECIES_JOLTIK},
	{34, 37, SPECIES_FOONGUS},
	{34, 35, SPECIES_FERROSEED},
	{34, 36, SPECIES_VIGOROTH},
	{34, 37, SPECIES_MANKEY},
	{35, 37, SPECIES_TRUMBEAK},
	{34, 36, SPECIES_SUDOWOODO},
	{34, 36, SPECIES_LOPUNNY},
	{34, 37, SPECIES_CORVISQUIRE},
	{35, 37, SPECIES_HERACROSS},
	{35, 37, SPECIES_CORVISQUIRE},
	{34, 36, SPECIES_HERACROSS},
};

const struct WildPokemon gPeradonForestSouth_WaterMons[] =
{
	{30, 35, SPECIES_MAGIKARP},
	{30, 35, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
};

const struct WildPokemon gPeradonForestSouth_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_CORPHISH},
	{25, 35, SPECIES_MAGIKARP},
	{25, 35, SPECIES_CORPHISH},
	{25, 35, SPECIES_CORPHISH},
	{40, 45, SPECIES_CORPHISH},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_MAGIKARP},
	{40, 45, SPECIES_MAGIKARP},
};

const struct WildPokemon gOrichelleGarden_LandMons[] =
{
	{43, 46, SPECIES_COMBEE},
	{42, 45, SPECIES_COMFEY},
	{43, 46, SPECIES_SUNFLORA},
	{44, 46, SPECIES_SHIINOTIC},
	{43, 46, SPECIES_FLORGES_ORANGE},
	{42, 45, SPECIES_VESPIQUEN},
	{43, 46, SPECIES_LOPUNNY},
	{42, 45, SPECIES_GARDEVOIR},
	{42, 45, SPECIES_ROSERADE},
	{43, 46, SPECIES_BRELOOM},
	{44, 46, SPECIES_WHIMSICOTT},
	{44, 46, SPECIES_WHIMSICOTT},
};

const struct WildPokemon gSeppireCoveOverworld_WaterMons[] =
{
	{45, 48, SPECIES_CARVANHA},
	{46, 49, SPECIES_SEADRA},
	{45, 48, SPECIES_LAPRAS},
	{46, 49, SPECIES_SHARPEDO},
	{47, 50, SPECIES_SHARPEDO},
};

const struct WildPokemon gSeppireCoveOverworld_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_SHELLDER},
	{25, 40, SPECIES_MAGIKARP},
	{25, 40, SPECIES_SHELLDER},
	{25, 40, SPECIES_SHELLDER},
	{45, 55, SPECIES_SHELLDER},
	{45, 55, SPECIES_DHELMISE},
	{45, 55, SPECIES_CLOYSTER},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_CLOYSTER},
};

const struct WildPokemon gSeppireCove1f_LandMons[] =
{
	{51, 56, SPECIES_SLOWPOKE},
	{51, 56, SPECIES_GOLBAT},
	{52, 57, SPECIES_SLOWBRO},
	{52, 57, SPECIES_BOLDORE},
	{52, 57, SPECIES_BOLDORE},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_SLOWPOKE},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_SLOWKING},
	{52, 58, SPECIES_SLOWKING},
};

const struct WildPokemon gSeppireCoveB2f_LandMons[] =
{
	{51, 56, SPECIES_SLOWPOKE},
	{51, 56, SPECIES_GOLBAT},
	{52, 57, SPECIES_SLOWBRO},
	{52, 57, SPECIES_BOLDORE},
	{52, 57, SPECIES_BOLDORE},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_SLOWPOKE},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_SLOWKING},
	{52, 58, SPECIES_SLOWKING},
};

const struct WildPokemon gSeppireCoveB2f_WaterMons[] =
{
	{51, 56, SPECIES_SEADRA},
	{51, 56, SPECIES_BINACLE},
	{52, 57, SPECIES_CORSOLA_G},
	{52, 57, SPECIES_CORSOLA_G},
	{55, 60, SPECIES_KINGDRA},
};

const struct WildPokemon gSeppireCoveB2f_RockMons[] =
{
	{50, 55, SPECIES_CARBINK},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
};

const struct WildPokemon gSeppireCoveB2f_FishingMons[] =
{
	{5, 40, SPECIES_HORSEA},
	{5, 40, SPECIES_BINACLE},
	{25, 45, SPECIES_SEADRA},
	{25, 45, SPECIES_BINACLE},
	{25, 45, SPECIES_BINACLE},
	{50, 60, SPECIES_SEADRA},
	{50, 60, SPECIES_BARBARACLE},
	{50, 60, SPECIES_CORSOLA_G},
	{50, 60, SPECIES_CURSOLA},
	{50, 60, SPECIES_KINGDRA},
};

const struct WildPokemon gSeppireCoveB1f_LandMons[] =
{
	{51, 56, SPECIES_SLOWPOKE},
	{51, 56, SPECIES_GOLBAT},
	{52, 57, SPECIES_SLOWBRO},
	{52, 57, SPECIES_BOLDORE},
	{52, 57, SPECIES_BOLDORE},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_SLOWPOKE},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_SLOWKING},
	{52, 58, SPECIES_SLOWKING},
};

const struct WildPokemon gSeppireCoveB1f_RockMons[] =
{
	{50, 55, SPECIES_CARBINK},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
};

const struct WildPokemon gMimmettJungleCenter_LandMons[] =
{
	{46, 49, SPECIES_CROAGUNK},
	{47, 50, SPECIES_CARNIVINE},
	{46, 49, SPECIES_JOLTIK},
	{47, 50, SPECIES_TOXICROAK},
	{46, 49, SPECIES_VIGOROTH},
	{47, 50, SPECIES_GALVANTULA},
	{47, 50, SPECIES_ORANGURU},
	{46, 49, SPECIES_PASSIMIAN},
	{47, 50, SPECIES_TOUCANNON},
	{48, 51, SPECIES_TOUCANNON},
	{47, 50, SPECIES_SLAKING},
	{48, 51, SPECIES_SLAKING},
};

const struct WildPokemon gMimmettJungleSouth_LandMons[] =
{
	{46, 49, SPECIES_CROAGUNK},
	{47, 50, SPECIES_CARNIVINE},
	{46, 49, SPECIES_JOLTIK},
	{47, 50, SPECIES_TOXICROAK},
	{46, 49, SPECIES_VIGOROTH},
	{47, 50, SPECIES_GALVANTULA},
	{47, 50, SPECIES_ORANGURU},
	{46, 49, SPECIES_PASSIMIAN},
	{47, 50, SPECIES_TOUCANNON},
	{48, 51, SPECIES_TOUCANNON},
	{47, 50, SPECIES_SLAKING},
	{48, 51, SPECIES_SLAKING},
};

const struct WildPokemon gMimmettJungleEast_LandMons[] =
{
	{46, 49, SPECIES_CROAGUNK},
	{47, 50, SPECIES_CARNIVINE},
	{46, 49, SPECIES_JOLTIK},
	{47, 50, SPECIES_TOXICROAK},
	{46, 49, SPECIES_VIGOROTH},
	{47, 50, SPECIES_GALVANTULA},
	{47, 50, SPECIES_ORANGURU},
	{46, 49, SPECIES_PASSIMIAN},
	{47, 50, SPECIES_TOUCANNON},
	{48, 51, SPECIES_TOUCANNON},
	{47, 50, SPECIES_SLAKING},
	{48, 51, SPECIES_SLAKING},
};

const struct WildPokemon gSeppireCoveSideRoom_LandMons[] =
{
	{51, 56, SPECIES_SLOWPOKE},
	{51, 56, SPECIES_GOLBAT},
	{52, 57, SPECIES_SLOWBRO},
	{52, 57, SPECIES_BOLDORE},
	{52, 57, SPECIES_BOLDORE},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_MISDREAVUS},
	{51, 56, SPECIES_SLOWPOKE},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_MISMAGIUS},
	{52, 58, SPECIES_SLOWKING},
	{52, 58, SPECIES_SLOWKING},
};

const struct WildPokemon gSeppireCoveSideRoom_WaterMons[] =
{
	{51, 56, SPECIES_SEADRA},
	{51, 56, SPECIES_BINACLE},
	{52, 57, SPECIES_CORSOLA_G},
	{52, 57, SPECIES_CORSOLA_G},
	{55, 60, SPECIES_KINGDRA},
};

const struct WildPokemon gSeppireCoveSideRoom_FishingMons[] =
{
	{5, 40, SPECIES_HORSEA},
	{5, 40, SPECIES_BINACLE},
	{25, 45, SPECIES_SEADRA},
	{25, 45, SPECIES_BINACLE},
	{25, 45, SPECIES_BINACLE},
	{50, 60, SPECIES_SEADRA},
	{50, 60, SPECIES_BARBARACLE},
	{50, 60, SPECIES_CORSOLA_G},
	{50, 60, SPECIES_CURSOLA},
	{50, 60, SPECIES_KINGDRA},
};

const struct WildPokemon gMimmettJungleNorth_LandMons[] =
{
	{46, 49, SPECIES_CROAGUNK},
	{47, 50, SPECIES_CARNIVINE},
	{46, 49, SPECIES_JOLTIK},
	{47, 50, SPECIES_TOXICROAK},
	{46, 49, SPECIES_VIGOROTH},
	{47, 50, SPECIES_GALVANTULA},
	{47, 50, SPECIES_ORANGURU},
	{46, 49, SPECIES_PASSIMIAN},
	{47, 50, SPECIES_TOUCANNON},
	{48, 51, SPECIES_TOUCANNON},
	{47, 50, SPECIES_SLAKING},
	{48, 51, SPECIES_SLAKING},
};

const struct WildPokemon gHessonPass1f_LandMons[] =
{
	{30, 34, SPECIES_PAWNIARD},
	{31, 34, SPECIES_INKAY},
	{30, 33, SPECIES_MISDREAVUS},
	{29, 34, SPECIES_SHIELDON},
	{31, 35, SPECIES_SHIELDON},
	{30, 34, SPECIES_SHUCKLE},
	{31, 33, SPECIES_SHUCKLE},
	{30, 34, SPECIES_LILEEP},
	{31, 33, SPECIES_LILEEP},
	{30, 35, SPECIES_WOBBUFFET},
	{31, 34, SPECIES_TYRUNT},
	{29, 33, SPECIES_WOBBUFFET},
};

const struct WildPokemon gHessonPass1f_RockMons[] =
{
	{30, 35, SPECIES_BOLDORE},
	{30, 35, SPECIES_CARBINK},
	{30, 35, SPECIES_KLINK},
	{30, 35, SPECIES_KLINK},
	{30, 35, SPECIES_KLINK},
};

const struct WildPokemon gHessonPass2f_LandMons[] =
{
	{52, 54, SPECIES_BISHARP},
	{52, 55, SPECIES_KLANG},
	{51, 53, SPECIES_WOBBUFFET},
	{51, 53, SPECIES_MALAMAR},
	{52, 54, SPECIES_SCRAFTY},
	{51, 54, SPECIES_MISMAGIUS},
	{51, 53, SPECIES_TYRANTRUM},
	{50, 53, SPECIES_BASTIODON},
	{50, 54, SPECIES_NOIBAT},
	{51, 54, SPECIES_BOLDORE},
	{52, 55, SPECIES_NOIBAT},
	{52, 55, SPECIES_NOIVERN},
};

const struct WildPokemon gHessonPass2f_RockMons[] =
{
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_KLANG},
	{50, 55, SPECIES_GIGALITH},
	{50, 55, SPECIES_KLANG},
	{50, 55, SPECIES_KLANG},
};

const struct WildPokemon gHessonPassB1f_LandMons[] =
{
	{30, 34, SPECIES_PAWNIARD},
	{31, 34, SPECIES_INKAY},
	{30, 33, SPECIES_MISDREAVUS},
	{29, 34, SPECIES_SHIELDON},
	{31, 35, SPECIES_SHIELDON},
	{30, 34, SPECIES_SHUCKLE},
	{31, 33, SPECIES_SHUCKLE},
	{30, 34, SPECIES_LILEEP},
	{31, 33, SPECIES_LILEEP},
	{30, 35, SPECIES_WOBBUFFET},
	{31, 34, SPECIES_TYRUNT},
	{29, 33, SPECIES_WOBBUFFET},
};

const struct WildPokemon gHessonPassB1f_RockMons[] =
{
	{30, 35, SPECIES_BOLDORE},
	{30, 35, SPECIES_CARBINK},
	{30, 35, SPECIES_KLINK},
	{30, 35, SPECIES_KLINK},
	{30, 35, SPECIES_KLINK},
};

const struct WildPokemon gCalicinBay_LandMons[] =
{
	{40, 42, SPECIES_SNEASEL},
	{40, 42, SPECIES_BERGMITE},
	{41, 44, SPECIES_AMAURA},
	{41, 43, SPECIES_CRABOMINABLE},
	{41, 44, SPECIES_SNOM},
	{41, 43, SPECIES_CORVISQUIRE},
	{42, 43, SPECIES_AVALUGG},
	{42, 44, SPECIES_SNEASEL},
	{42, 44, SPECIES_AURORUS},
	{42, 44, SPECIES_MAMOSWINE},
	{42, 44, SPECIES_AURORUS},
	{42, 44, SPECIES_MAMOSWINE},
};

const struct WildPokemon gCalicinBay_WaterMons[] =
{
	{44, 48, SPECIES_SHELLDER},
	{45, 49, SPECIES_CLOYSTER},
	{44, 48, SPECIES_LAPRAS},
	{45, 48, SPECIES_LAPRAS},
	{44, 48, SPECIES_LAPRAS},
};

const struct WildPokemon gCalicinBay_FishingMons[] =
{
	{5, 40, SPECIES_BINACLE},
	{5, 40, SPECIES_SHELLDER},
	{25, 48, SPECIES_SHELLDER},
	{25, 48, SPECIES_CHINCHOU},
	{25, 48, SPECIES_BINACLE},
	{45, 55, SPECIES_CLOYSTER},
	{45, 55, SPECIES_BARBARACLE},
	{45, 55, SPECIES_LANTURN},
	{45, 55, SPECIES_CLOYSTER},
	{45, 55, SPECIES_BARBARACLE},
};

const struct WildPokemon gUteyanRuinsOverworld_LandMons[] =
{
	{53, 56, SPECIES_ELGYEM},
	{53, 56, SPECIES_DOTTLER},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_BEHEEYEM},
	{54, 58, SPECIES_HATTREM},
	{54, 57, SPECIES_HATTREM},
	{53, 56, SPECIES_ORBEETLE},
	{54, 57, SPECIES_ORBEETLE},
	{54, 57, SPECIES_GARDEVOIR},
	{54, 58, SPECIES_GARDEVOIR},
	{54, 58, SPECIES_HATTERENE},
	{54, 58, SPECIES_HATTERENE},
};

const struct WildPokemon gUteyanRuinsOverworld_RockMons[] =
{
	{55, 60, SPECIES_BOLDORE},
	{55, 60, SPECIES_GIGALITH},
	{55, 60, SPECIES_KLINKLANG},
	{55, 60, SPECIES_KLINKLANG},
	{55, 60, SPECIES_KLINKLANG},
};

const struct WildPokemon gUteyanRuinsCave1f_LandMons[] =
{
	{53, 56, SPECIES_NOIBAT},
	{53, 56, SPECIES_GOLBAT},
	{54, 57, SPECIES_DRILBUR},
	{54, 57, SPECIES_DRILBUR},
	{54, 58, SPECIES_HAKAMO_O},
	{54, 57, SPECIES_EXCADRILL},
	{53, 56, SPECIES_KLANG},
	{54, 57, SPECIES_KLANG},
	{54, 57, SPECIES_CROBAT},
	{54, 58, SPECIES_NOIVERN},
	{54, 58, SPECIES_NOIVERN},
	{54, 58, SPECIES_CROBAT},
};

const struct WildPokemon gUteyanRuinsCave1f_WaterMons[] =
{
	{52, 56, SPECIES_MAREANIE},
	{55, 57, SPECIES_CORSOLA_G},
	{55, 57, SPECIES_TOXAPEX},
	{57, 58, SPECIES_CORSOLA_G},
	{56, 59, SPECIES_CORSOLA_G},
};

const struct WildPokemon gUteyanRuinsCave1f_RockMons[] =
{
	{55, 60, SPECIES_BOLDORE},
	{55, 60, SPECIES_GIGALITH},
	{55, 60, SPECIES_KLINKLANG},
	{55, 60, SPECIES_KLINKLANG},
	{55, 60, SPECIES_KLINKLANG},
};

const struct WildPokemon gUteyanRuinsCave1f_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_MAGIKARP},
	{30, 40, SPECIES_MAGIKARP},
	{30, 40, SPECIES_BINACLE},
	{30, 40, SPECIES_BINACLE},
	{50, 60, SPECIES_BARBARACLE},
	{50, 60, SPECIES_GYARADOS},
	{50, 60, SPECIES_BINACLE},
	{50, 60, SPECIES_BINACLE},
	{50, 60, SPECIES_MAGIKARP},
};

const struct WildPokemon gUteyanRuinsCave2f_LandMons[] =
{
	{53, 56, SPECIES_NOIBAT},
	{53, 56, SPECIES_GOLBAT},
	{54, 57, SPECIES_DRILBUR},
	{54, 57, SPECIES_DRILBUR},
	{54, 58, SPECIES_HAKAMO_O},
	{54, 57, SPECIES_EXCADRILL},
	{53, 56, SPECIES_KLANG},
	{54, 57, SPECIES_KLANG},
	{54, 57, SPECIES_CROBAT},
	{54, 58, SPECIES_NOIVERN},
	{54, 58, SPECIES_NOIVERN},
	{54, 58, SPECIES_CROBAT},
};

const struct WildPokemon gUteyanRuinsCave2f_WaterMons[] =
{
	{52, 56, SPECIES_MAREANIE},
	{55, 57, SPECIES_CORSOLA_G},
	{55, 57, SPECIES_TOXAPEX},
	{57, 58, SPECIES_CORSOLA_G},
	{56, 59, SPECIES_CORSOLA_G},
};

const struct WildPokemon gUteyanRuinsCave2f_RockMons[] =
{
	{55, 60, SPECIES_BOLDORE},
	{55, 60, SPECIES_GIGALITH},
	{55, 60, SPECIES_KLINKLANG},
	{55, 60, SPECIES_KLINKLANG},
	{55, 60, SPECIES_KLINKLANG},
};

const struct WildPokemon gUteyanRuinsCave2f_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_MAGIKARP},
	{30, 40, SPECIES_MAGIKARP},
	{30, 40, SPECIES_BINACLE},
	{30, 40, SPECIES_BINACLE},
	{50, 60, SPECIES_BARBARACLE},
	{50, 60, SPECIES_GYARADOS},
	{50, 60, SPECIES_BINACLE},
	{50, 60, SPECIES_BINACLE},
	{50, 60, SPECIES_MAGIKARP},
};

const struct WildPokemon gCarnelidgeVolcanoExterior_LandMons[] =
{
	{49, 52, SPECIES_SLUGMA},
	{50, 53, SPECIES_BOLDORE},
	{49, 52, SPECIES_SALANDIT},
	{49, 52, SPECIES_MINIOR_SHIELD},
	{49, 52, SPECIES_FLETCHINDER},
	{50, 53, SPECIES_TORKOAL},
	{50, 53, SPECIES_MINIOR_SHIELD},
	{49, 52, SPECIES_SKARMORY},
	{50, 53, SPECIES_SLUGMA},
	{49, 52, SPECIES_BOLDORE},
	{49, 52, SPECIES_TALONFLAME},
	{50, 53, SPECIES_SLUGMA},
};

const struct WildPokemon gCarnelidgeVolcanoExterior_RockMons[] =
{
	{48, 53, SPECIES_BOLDORE},
	{48, 53, SPECIES_MINIOR_SHIELD},
	{48, 53, SPECIES_MINIOR_SHIELD},
	{48, 53, SPECIES_GIGALITH},
	{48, 53, SPECIES_GIGALITH},
};

const struct WildPokemon gCarnelidgeVolcanoF1_LandMons[] =
{
	{49, 52, SPECIES_TORKOAL},
	{50, 53, SPECIES_CARKOL},
	{49, 52, SPECIES_TORKOAL},
	{49, 52, SPECIES_CARKOL},
	{49, 52, SPECIES_COALOSSAL},
	{50, 53, SPECIES_MAGCARGO},
	{50, 53, SPECIES_TURTONATOR},
	{49, 52, SPECIES_TURTONATOR},
	{50, 53, SPECIES_GIGALITH},
	{49, 52, SPECIES_CENTISKORCH},
	{50, 53, SPECIES_VOLCARONA},
	{50, 53, SPECIES_VOLCARONA},
};

const struct WildPokemon gCarnelidgeVolcanoF1_WaterMons[] =
{
	{49, 52, SPECIES_SLUGMA},
	{50, 53, SPECIES_SLUGMA},
	{50, 52, SPECIES_MAGCARGO},
	{50, 53, SPECIES_MAGCARGO},
	{50, 55, SPECIES_MAGCARGO},
};

const struct WildPokemon gCarnelidgeVolcanoF1_RockMons[] =
{
	{48, 53, SPECIES_CARKOL},
	{48, 53, SPECIES_CARBINK},
	{48, 53, SPECIES_CARBINK},
	{48, 53, SPECIES_COALOSSAL},
	{48, 53, SPECIES_COALOSSAL},
};

const struct WildPokemon gCarnelidgeVolcanoVolcanionRoom_LandMons[] =
{
	{49, 52, SPECIES_TORKOAL},
	{50, 53, SPECIES_CARKOL},
	{49, 52, SPECIES_TORKOAL},
	{49, 52, SPECIES_CARKOL},
	{49, 52, SPECIES_COALOSSAL},
	{50, 53, SPECIES_MAGCARGO},
	{50, 53, SPECIES_TURTONATOR},
	{49, 52, SPECIES_TURTONATOR},
	{50, 53, SPECIES_GIGALITH},
	{49, 52, SPECIES_CENTISKORCH},
	{50, 53, SPECIES_VOLCARONA},
	{50, 53, SPECIES_VOLCARONA},
};

const struct WildPokemon gCarnelidgeVolcanoVolcanionRoom_RockMons[] =
{
	{48, 53, SPECIES_CARKOL},
	{48, 53, SPECIES_CARBINK},
	{48, 53, SPECIES_CARBINK},
	{48, 53, SPECIES_COALOSSAL},
	{48, 53, SPECIES_COALOSSAL},
};

const struct WildPokemon gCarnelidgeVolcanoF2_LandMons[] =
{
	{49, 52, SPECIES_TORKOAL},
	{50, 53, SPECIES_CARKOL},
	{49, 52, SPECIES_TORKOAL},
	{49, 52, SPECIES_CARKOL},
	{49, 52, SPECIES_COALOSSAL},
	{50, 53, SPECIES_MAGCARGO},
	{50, 53, SPECIES_TURTONATOR},
	{49, 52, SPECIES_TURTONATOR},
	{50, 53, SPECIES_GIGALITH},
	{49, 52, SPECIES_CENTISKORCH},
	{50, 53, SPECIES_VOLCARONA},
	{50, 53, SPECIES_VOLCARONA},
};

const struct WildPokemon gCarnelidgeVolcanoF2_WaterMons[] =
{
	{49, 52, SPECIES_SLUGMA},
	{50, 53, SPECIES_SLUGMA},
	{50, 52, SPECIES_MAGCARGO},
	{50, 53, SPECIES_MAGCARGO},
	{50, 55, SPECIES_MAGCARGO},
};

const struct WildPokemon gCarnelidgeVolcanoF3_LandMons[] =
{
	{49, 52, SPECIES_TORKOAL},
	{50, 53, SPECIES_CARKOL},
	{49, 52, SPECIES_TORKOAL},
	{49, 52, SPECIES_CARKOL},
	{49, 52, SPECIES_COALOSSAL},
	{50, 53, SPECIES_MAGCARGO},
	{50, 53, SPECIES_TURTONATOR},
	{49, 52, SPECIES_TURTONATOR},
	{50, 53, SPECIES_GIGALITH},
	{49, 52, SPECIES_CENTISKORCH},
	{50, 53, SPECIES_VOLCARONA},
	{50, 53, SPECIES_VOLCARONA},
};

const struct WildPokemon gTormaCaveB2f_LandMons[] =
{
	{9, 13, SPECIES_CUBCHOO},
	{10, 12, SPECIES_SNORUNT},
	{11, 14, SPECIES_SWINUB},
	{8, 13, SPECIES_SWINUB},
	{9, 14, SPECIES_DARUMAKA_G},
	{10, 13, SPECIES_SNEASEL},
	{11, 14, SPECIES_SNORUNT},
	{9, 14, SPECIES_SNOM},
	{10, 12, SPECIES_SWINUB},
	{9, 13, SPECIES_SNOM},
	{11, 14, SPECIES_SWINUB},
	{12, 13, SPECIES_SNOM},
};

const struct WildPokemon gTormaCaveB2f_RockMons[] =
{
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_ROLYCOLY},
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_CARBINK},
	{10, 15, SPECIES_CARBINK},
};

const struct WildPokemon gCarnelidgeVolcanoBf1_LandMons[] =
{
	{49, 52, SPECIES_TORKOAL},
	{50, 53, SPECIES_CARKOL},
	{49, 52, SPECIES_TORKOAL},
	{49, 52, SPECIES_CARKOL},
	{49, 52, SPECIES_COALOSSAL},
	{50, 53, SPECIES_MAGCARGO},
	{50, 53, SPECIES_TURTONATOR},
	{49, 52, SPECIES_TURTONATOR},
	{50, 53, SPECIES_GIGALITH},
	{49, 52, SPECIES_CENTISKORCH},
	{50, 53, SPECIES_VOLCARONA},
	{50, 53, SPECIES_VOLCARONA},
};

const struct WildPokemon gCarnelidgeVolcanoBf1_WaterMons[] =
{
	{49, 52, SPECIES_SLUGMA},
	{50, 53, SPECIES_SLUGMA},
	{50, 52, SPECIES_MAGCARGO},
	{50, 53, SPECIES_MAGCARGO},
	{50, 55, SPECIES_MAGCARGO},
};

const struct WildPokemon gCarnelidgeVolcanoBf1_RockMons[] =
{
	{48, 53, SPECIES_CARKOL},
	{48, 53, SPECIES_CARBINK},
	{48, 53, SPECIES_CARBINK},
	{48, 53, SPECIES_COALOSSAL},
	{48, 53, SPECIES_COALOSSAL},
};

const struct WildPokemon gVictoryRoad3f_LandMons[] =
{
	{54, 57, SPECIES_GOLBAT},
	{54, 57, SPECIES_BOLDORE},
	{55, 58, SPECIES_SCRAFTY},
	{55, 58, SPECIES_KANGASKHAN},
	{55, 59, SPECIES_HOUNDOOM},
	{55, 58, SPECIES_COALOSSAL},
	{54, 57, SPECIES_KLINKLANG},
	{55, 58, SPECIES_NOIVERN},
	{55, 58, SPECIES_CROBAT},
	{55, 59, SPECIES_MAMOSWINE},
	{55, 59, SPECIES_GARCHOMP},
	{55, 59, SPECIES_GARCHOMP},
};

const struct WildPokemon gVictoryRoadOutside_LandMons[] =
{
	{54, 57, SPECIES_MIENSHAO},
	{54, 57, SPECIES_SKARMORY},
	{55, 58, SPECIES_WEEZING_G},
	{55, 58, SPECIES_HELIOLISK},
	{55, 59, SPECIES_MORPEKO},
	{55, 58, SPECIES_PRIMEAPE},
	{54, 57, SPECIES_HELIOLISK},
	{55, 58, SPECIES_CRABOMINABLE},
	{55, 58, SPECIES_KOMMO_O},
	{55, 59, SPECIES_HATTERENE},
	{55, 59, SPECIES_KOMMO_O},
	{55, 59, SPECIES_HATTERENE},
};

const struct WildPokemon gVictoryRoadOutside_WaterMons[] =
{
	{54, 59, SPECIES_LANTURN},
	{55, 60, SPECIES_SEADRA},
	{55, 60, SPECIES_SEADRA},
	{57, 60, SPECIES_LAPRAS},
	{56, 59, SPECIES_LAPRAS},
};

const struct WildPokemon gVictoryRoadOutside_FishingMons[] =
{
	{5, 20, SPECIES_SLOWPOKE},
	{5, 20, SPECIES_SLOWPOKE},
	{25, 50, SPECIES_SLOWPOKE},
	{25, 50, SPECIES_SLOWPOKE},
	{25, 50, SPECIES_DRATINI},
	{55, 60, SPECIES_SLOWBRO},
	{55, 60, SPECIES_DRATINI},
	{55, 60, SPECIES_DRAGONAIR},
	{55, 60, SPECIES_DRATINI},
	{55, 60, SPECIES_DRAGONITE},
};

const struct WildPokemon gVictoryRoadBackRoom_LandMons[] =
{
	{54, 57, SPECIES_GOLBAT},
	{54, 57, SPECIES_BOLDORE},
	{55, 58, SPECIES_SCRAFTY},
	{55, 58, SPECIES_KANGASKHAN},
	{55, 59, SPECIES_HOUNDOOM},
	{55, 58, SPECIES_COALOSSAL},
	{54, 57, SPECIES_KLINKLANG},
	{55, 58, SPECIES_NOIVERN},
	{55, 58, SPECIES_CROBAT},
	{55, 59, SPECIES_MAMOSWINE},
	{55, 59, SPECIES_DURALUDON},
	{55, 59, SPECIES_DURALUDON},
};

const struct WildPokemon gRoute20_LandMons[] =
{
	{46, 48, SPECIES_COPPERAJAH},
	{45, 48, SPECIES_CARNIVINE},
	{46, 49, SPECIES_KANGASKHAN},
	{45, 48, SPECIES_LITLEO},
	{46, 49, SPECIES_PYROAR},
	{46, 49, SPECIES_MUDSDALE},
	{45, 48, SPECIES_HIPPOWDON},
	{45, 49, SPECIES_AMOONGUSS},
	{46, 49, SPECIES_YAMASK_G},
	{45, 48, SPECIES_FERROTHORN},
	{45, 49, SPECIES_YAMASK_G},
	{44, 48, SPECIES_BLISSEY},
};

const struct WildPokemon gRoute20Cave_LandMons[] =
{
	{46, 48, SPECIES_LITLEO},
	{45, 48, SPECIES_PYROAR},
	{46, 49, SPECIES_LITLEO},
	{45, 48, SPECIES_PYROAR},
	{46, 49, SPECIES_GOLBAT},
	{46, 49, SPECIES_GOLBAT},
	{45, 48, SPECIES_GOLBAT},
	{45, 49, SPECIES_NOIBAT},
	{46, 49, SPECIES_NOIBAT},
	{45, 48, SPECIES_NOIBAT},
	{45, 49, SPECIES_NOIVERN},
	{44, 48, SPECIES_NOIVERN},
};

const struct WildPokemon gRoute20Cave_RockMons[] =
{
	{45, 50, SPECIES_CARKOL},
	{45, 50, SPECIES_SHUCKLE},
	{45, 50, SPECIES_BOLDORE},
	{45, 50, SPECIES_BOLDORE},
	{45, 50, SPECIES_BOLDORE},
};

const struct WildPokemon gRoute23Cave_LandMons[] =
{
	{47, 51, SPECIES_DRILBUR},
	{47, 52, SPECIES_KLANG},
	{48, 51, SPECIES_GOLBAT},
	{47, 52, SPECIES_CARBINK},
	{47, 52, SPECIES_MAWILE},
	{46, 52, SPECIES_SABLEYE},
	{46, 52, SPECIES_MAWILE},
	{47, 51, SPECIES_SABLEYE},
	{48, 52, SPECIES_EXCADRILL},
	{47, 51, SPECIES_KLINK},
	{48, 53, SPECIES_EXCADRILL},
	{48, 53, SPECIES_KLINK},
};

const struct WildPokemon gRoute23Cave_WaterMons[] =
{
	{47, 51, SPECIES_SLOWPOKE},
	{48, 50, SPECIES_SHELLOS},
	{46, 51, SPECIES_SHELLOS},
	{46, 51, SPECIES_SLOWPOKE},
	{48, 52, SPECIES_SLOWBRO},
};

const struct WildPokemon gRoute23Cave_FishingMons[] =
{
	{5, 30, SPECIES_MAGIKARP},
	{5, 30, SPECIES_HORSEA},
	{25, 35, SPECIES_HORSEA},
	{25, 35, SPECIES_MAGIKARP},
	{25, 35, SPECIES_MAGIKARP},
	{45, 55, SPECIES_SEADRA},
	{45, 55, SPECIES_SEADRA},
	{45, 55, SPECIES_HORSEA},
	{45, 55, SPECIES_HORSEA},
	{45, 55, SPECIES_SEADRA},
};

const struct WildPokemon gRoute12ScaldingSpaBackRoom_LandMons[] =
{
	{36, 39, SPECIES_SLUGMA},
	{35, 38, SPECIES_CARKOL},
	{35, 39, SPECIES_SALANDIT},
	{36, 37, SPECIES_TORKOAL},
	{36, 38, SPECIES_ZUBAT},
	{36, 39, SPECIES_KOFFING_G},
	{35, 38, SPECIES_SALAZZLE},
	{36, 39, SPECIES_GOLBAT},
	{35, 37, SPECIES_KOFFING_G},
	{36, 38, SPECIES_SLUGMA},
	{35, 38, SPECIES_TURTONATOR},
	{36, 39, SPECIES_TURTONATOR},
};

const struct WildPokemon gRoute12ScaldingSpaBackRoom_RockMons[] =
{
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
};

const struct WildPokemon gRoute12ScaldingSpaGlastrierHall_LandMons[] =
{
	{36, 39, SPECIES_SLUGMA},
	{35, 38, SPECIES_CARKOL},
	{35, 39, SPECIES_SALANDIT},
	{36, 37, SPECIES_TORKOAL},
	{36, 38, SPECIES_ZUBAT},
	{36, 39, SPECIES_KOFFING_G},
	{35, 38, SPECIES_SALAZZLE},
	{36, 39, SPECIES_GOLBAT},
	{35, 37, SPECIES_KOFFING_G},
	{36, 38, SPECIES_SLUGMA},
	{35, 38, SPECIES_TURTONATOR},
	{36, 39, SPECIES_TURTONATOR},
};

const struct WildPokemon gRoute12ScaldingSpaGlastrierHall_RockMons[] =
{
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
	{35, 40, SPECIES_MINIOR_SHIELD},
};

const struct WildPokemon gVictoryRoad1f_LandMons[] =
{
	{54, 57, SPECIES_GOLBAT},
	{54, 57, SPECIES_BOLDORE},
	{55, 58, SPECIES_SCRAFTY},
	{55, 58, SPECIES_KANGASKHAN},
	{55, 59, SPECIES_HOUNDOOM},
	{55, 58, SPECIES_COALOSSAL},
	{54, 57, SPECIES_KLINKLANG},
	{55, 58, SPECIES_NOIVERN},
	{55, 58, SPECIES_CROBAT},
	{55, 59, SPECIES_MAMOSWINE},
	{55, 59, SPECIES_GARCHOMP},
	{55, 59, SPECIES_GARCHOMP},
};

const struct WildPokemon gVictoryRoad1f_WaterMons[] =
{
	{54, 59, SPECIES_MAREANIE},
	{55, 60, SPECIES_TOXAPEX},
	{55, 60, SPECIES_DHELMISE},
	{57, 60, SPECIES_TOXAPEX},
	{56, 59, SPECIES_TOXAPEX},
};

const struct WildPokemon gVictoryRoad1f_FishingMons[] =
{
	{5, 20, SPECIES_SLOWPOKE},
	{5, 20, SPECIES_SLOWPOKE},
	{25, 50, SPECIES_SLOWPOKE},
	{25, 50, SPECIES_SLOWPOKE},
	{25, 50, SPECIES_DRATINI},
	{55, 60, SPECIES_SLOWBRO},
	{55, 60, SPECIES_DRATINI},
	{55, 60, SPECIES_DRAGONAIR},
	{55, 60, SPECIES_DRATINI},
	{55, 60, SPECIES_DRAGONAIR},
};

const struct WildPokemon gVictoryRoad2f_LandMons[] =
{
	{54, 57, SPECIES_GOLBAT},
	{54, 57, SPECIES_BOLDORE},
	{55, 58, SPECIES_SCRAFTY},
	{55, 58, SPECIES_KANGASKHAN},
	{55, 59, SPECIES_HOUNDOOM},
	{55, 58, SPECIES_COALOSSAL},
	{54, 57, SPECIES_KLINKLANG},
	{55, 58, SPECIES_NOIVERN},
	{55, 58, SPECIES_CROBAT},
	{55, 59, SPECIES_MAMOSWINE},
	{55, 59, SPECIES_GARCHOMP},
	{55, 59, SPECIES_GARCHOMP},
};

const struct WildPokemon gRoute12West_LandMons[] =
{
	{39, 41, SPECIES_DARUMAKA_G},
	{39, 41, SPECIES_CUBCHOO},
	{40, 43, SPECIES_DELIBIRD},
	{40, 42, SPECIES_AMAURA},
	{40, 43, SPECIES_STONJOURNER},
	{40, 42, SPECIES_CASTFORM},
	{41, 43, SPECIES_GLALIE},
	{41, 43, SPECIES_PILOSWINE},
	{39, 42, SPECIES_BEARTIC},
	{39, 42, SPECIES_DARMANITAN_G},
	{39, 43, SPECIES_BEARTIC},
	{39, 43, SPECIES_DARMANITAN_G},
};

const struct WildPokemon gRoute12West_WaterMons[] =
{
	{42, 47, SPECIES_SHELLDER},
	{42, 47, SPECIES_CLOYSTER},
	{42, 47, SPECIES_SHELLDER},
	{42, 47, SPECIES_SHELLDER},
	{42, 47, SPECIES_SHELLDER},
};

const struct WildPokemon gRoute12West_RockMons[] =
{
	{40, 45, SPECIES_CARBINK},
	{40, 45, SPECIES_BOLDORE},
	{40, 45, SPECIES_CARBINK},
	{40, 45, SPECIES_CARBINK},
	{40, 45, SPECIES_CARBINK},
};

const struct WildPokemon gRoute12West_FishingMons[] =
{
	{35, 45, SPECIES_MAGIKARP},
	{35, 45, SPECIES_FRILLISH},
	{40, 45, SPECIES_FRILLISH},
	{40, 45, SPECIES_BINACLE},
	{40, 45, SPECIES_BINACLE},
	{50, 55, SPECIES_FRILLISH},
	{50, 55, SPECIES_BINACLE},
	{50, 57, SPECIES_JELLICENT},
	{50, 57, SPECIES_BARBARACLE},
	{50, 57, SPECIES_BARBARACLE},
};

const struct WildPokemon gProfessorsConservatoryGrassArea_LandMons[] =
{
	{5, 5, SPECIES_TREECKO},
	{5, 5, SPECIES_TURTWIG},
	{5, 5, SPECIES_CHESPIN},
	{5, 5, SPECIES_GROOKEY},
	{5, 5, SPECIES_BULBASAUR},
	{5, 5, SPECIES_CHIKORITA},
	{5, 5, SPECIES_CHESPIN},
	{5, 5, SPECIES_GROOKEY},
	{5, 5, SPECIES_SNIVY},
	{5, 5, SPECIES_ROWLET},
	{5, 5, SPECIES_SNIVY},
	{5, 5, SPECIES_ROWLET},
};

const struct WildPokemon gProfessorsConservatoryFireArea_LandMons[] =
{
	{5, 5, SPECIES_CHARMANDER},
	{5, 5, SPECIES_SCORBUNNY},
	{5, 5, SPECIES_TORCHIC},
	{5, 5, SPECIES_FENNEKIN},
	{5, 5, SPECIES_CHIMCHAR},
	{5, 5, SPECIES_LITTEN},
	{5, 5, SPECIES_TORCHIC},
	{5, 5, SPECIES_FENNEKIN},
	{5, 5, SPECIES_CYNDAQUIL},
	{5, 5, SPECIES_TEPIG},
	{5, 5, SPECIES_CYNDAQUIL},
	{5, 5, SPECIES_TEPIG},
};

const struct WildPokemon gProfessorsConservatoryWaterArea_LandMons[] =
{
	{5, 5, SPECIES_PIPLUP},
	{5, 5, SPECIES_OSHAWOTT},
	{5, 5, SPECIES_SOBBLE},
	{5, 5, SPECIES_FROAKIE},
	{5, 5, SPECIES_TOTODILE},
	{5, 5, SPECIES_MUDKIP},
	{5, 5, SPECIES_SOBBLE},
	{5, 5, SPECIES_FROAKIE},
	{5, 5, SPECIES_POPPLIO},
	{5, 5, SPECIES_SQUIRTLE},
	{5, 5, SPECIES_POPPLIO},
	{5, 5, SPECIES_SQUIRTLE},
};

const struct WildPokemon gRoute11North_LandMons[] =
{
	{31, 34, SPECIES_STUNFISK_G},
	{30, 33, SPECIES_WHIRLIPEDE},
	{29, 33, SPECIES_TIMBURR},
	{32, 33, SPECIES_HATTREM},
	{29, 33, SPECIES_FLOETTE_WHITE},
	{30, 33, SPECIES_THIEVUL},
	{29, 33, SPECIES_GURDURR},
	{30, 33, SPECIES_GURDURR},
	{29, 32, SPECIES_HATENNA},
	{30, 32, SPECIES_STUNFISK_G},
	{30, 33, SPECIES_HATENNA},
	{29, 32, SPECIES_STUNFISK_G},
};

const struct WildPokemon gRoute1_LandMons[] =
{
	{2, 3, SPECIES_BIDOOF},
	{2, 3, SPECIES_WINGULL},
	{2, 4, SPECIES_BIDOOF},
	{2, 4, SPECIES_WINGULL},
	{2, 3, SPECIES_SUNKERN},
	{2, 3, SPECIES_SUNKERN},
	{2, 4, SPECIES_YAMPER},
	{2, 4, SPECIES_YAMPER},
	{3, 4, SPECIES_BIDOOF},
	{3, 4, SPECIES_WINGULL},
	{4, 4, SPECIES_BIDOOF},
	{4, 4, SPECIES_WINGULL},
};

const struct WildPokemon gRoute1_WaterMons[] =
{
	{43, 46, SPECIES_WINGULL},
	{42, 48, SPECIES_BINACLE},
	{42, 46, SPECIES_SHELLDER},
	{43, 46, SPECIES_SHELLDER},
	{44, 48, SPECIES_SHELLDER},
};

const struct WildPokemon gRoute1_FishingMons[] =
{
	{5, 10, SPECIES_MAGIKARP},
	{5, 10, SPECIES_FRILLISH},
	{20, 24, SPECIES_HORSEA},
	{20, 25, SPECIES_SHELLDER},
	{21, 25, SPECIES_BINACLE},
	{45, 55, SPECIES_JELLICENT},
	{45, 55, SPECIES_SEADRA},
	{45, 55, SPECIES_BARBARACLE},
	{45, 55, SPECIES_SEADRA},
	{45, 55, SPECIES_BARBARACLE},
};

const struct WildPokemon gRoute2_LandMons[] =
{
	{3, 5, SPECIES_BUDEW},
	{2, 4, SPECIES_GRUBBIN},
	{3, 6, SPECIES_ROCKRUFF},
	{2, 6, SPECIES_NICKIT},
	{3, 6, SPECIES_NIDORAN_M},
	{3, 5, SPECIES_ROOKIDEE},
	{2, 4, SPECIES_NICKIT},
	{3, 6, SPECIES_NIDORAN_M},
	{2, 4, SPECIES_ROCKRUFF},
	{3, 5, SPECIES_ROOKIDEE},
	{3, 5, SPECIES_ROCKRUFF},
	{3, 5, SPECIES_ROOKIDEE},
};

const struct WildPokemon gRoute2_WaterMons[] =
{
	{35, 45, SPECIES_CORPHISH},
	{35, 45, SPECIES_MAGIKARP},
	{35, 45, SPECIES_CRAWDAUNT},
	{35, 45, SPECIES_CRAWDAUNT},
	{35, 45, SPECIES_GYARADOS},
};

const struct WildPokemon gRoute2_FishingMons[] =
{
	{8, 10, SPECIES_MAGIKARP},
	{8, 11, SPECIES_MAGIKARP},
	{20, 35, SPECIES_HORSEA},
	{20, 35, SPECIES_CORPHISH},
	{23, 35, SPECIES_CORPHISH},
	{40, 45, SPECIES_SEADRA},
	{40, 50, SPECIES_CRAWDAUNT},
	{40, 50, SPECIES_HORSEA},
	{40, 50, SPECIES_HORSEA},
	{40, 50, SPECIES_CORPHISH},
};

const struct WildPokemon gRoute3_LandMons[] =
{
	{7, 9, SPECIES_RATTATA_A},
	{6, 8, SPECIES_COMBEE},
	{7, 9, SPECIES_COMBEE},
	{6, 9, SPECIES_NICKIT},
	{7, 8, SPECIES_RALTS},
	{6, 8, SPECIES_RATTATA_A},
	{6, 8, SPECIES_ROOKIDEE},
	{7, 10, SPECIES_ROOKIDEE},
	{7, 9, SPECIES_NICKIT},
	{6, 9, SPECIES_RALTS},
	{7, 10, SPECIES_NICKIT},
	{5, 8, SPECIES_RALTS},
};

const struct WildPokemon gRoute3_RockMons[] =
{
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_ROLYCOLY},
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_CARBINK},
	{10, 15, SPECIES_CARBINK},
};

const struct WildPokemon gRoute4_LandMons[] =
{
	{9, 10, SPECIES_INKAY},
	{8, 11, SPECIES_NINCADA},
	{9, 12, SPECIES_RATTATA_A},
	{10, 12, SPECIES_ROOKIDEE},
	{10, 11, SPECIES_INKAY},
	{11, 13, SPECIES_ROOKIDEE},
	{9, 12, SPECIES_ROOKIDEE},
	{11, 13, SPECIES_RATTATA_A},
	{10, 12, SPECIES_WYNAUT},
	{11, 11, SPECIES_RALTS},
	{9, 11, SPECIES_WYNAUT},
	{10, 12, SPECIES_RALTS},
};

const struct WildPokemon gRoute4_RockMons[] =
{
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_ROLYCOLY},
	{10, 15, SPECIES_ROGGENROLA},
	{10, 15, SPECIES_CARBINK},
	{10, 15, SPECIES_CARBINK},
};

const struct WildPokemon gRoute5_LandMons[] =
{
	{12, 15, SPECIES_PACHIRISU},
	{11, 14, SPECIES_TIMBURR},
	{12, 14, SPECIES_COTTONEE},
	{10, 13, SPECIES_COTTONEE},
	{12, 15, SPECIES_TIMBURR},
	{11, 14, SPECIES_RATTATA_A},
	{10, 14, SPECIES_COTTONEE},
	{11, 15, SPECIES_NIDORAN_M},
	{11, 15, SPECIES_GIBLE},
	{12, 14, SPECIES_JANGMO_O},
	{10, 14, SPECIES_GIBLE},
	{11, 15, SPECIES_JANGMO_O},
};

const struct WildPokemon gRoute6_LandMons[] =
{
	{14, 19, SPECIES_ROSELIA},
	{15, 18, SPECIES_MORPEKO},
	{15, 19, SPECIES_BLIPBUG},
	{17, 18, SPECIES_FLETCHINDER},
	{15, 18, SPECIES_MIME_JR_G},
	{16, 19, SPECIES_NIDORINO},
	{16, 19, SPECIES_DITTO},
	{16, 20, SPECIES_DOTTLER},
	{15, 18, SPECIES_FARFETCHD_G},
	{16, 19, SPECIES_FARFETCHD_G},
	{15, 18, SPECIES_ROSELIA},
	{18, 20, SPECIES_ROSELIA},
};

const struct WildPokemon gRoute6_WaterMons[] =
{
	{25, 35, SPECIES_BINACLE},
	{27, 36, SPECIES_HORSEA},
	{25, 33, SPECIES_BINACLE},
	{28, 32, SPECIES_HORSEA},
	{27, 36, SPECIES_HORSEA},
};

const struct WildPokemon gRoute6_RockMons[] =
{
	{15, 25, SPECIES_ROGGENROLA},
	{20, 25, SPECIES_SHUCKLE},
	{25, 26, SPECIES_BOLDORE},
	{25, 26, SPECIES_BOLDORE},
	{25, 27, SPECIES_BOLDORE},
};

const struct WildPokemon gRoute6_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_CORPHISH},
	{20, 25, SPECIES_HORSEA},
	{20, 26, SPECIES_CORPHISH},
	{23, 25, SPECIES_CORPHISH},
	{30, 36, SPECIES_SEADRA},
	{33, 35, SPECIES_CRAWDAUNT},
	{32, 37, SPECIES_HORSEA},
	{30, 36, SPECIES_HORSEA},
	{32, 36, SPECIES_CORPHISH},
};

const struct WildPokemon gRoute7_LandMons[] =
{
	{6, 9, SPECIES_LILLIPUP},
	{6, 8, SPECIES_FLETCHLING},
	{6, 9, SPECIES_FARFETCHD_G},
	{6, 8, SPECIES_FARFETCHD_G},
	{7, 9, SPECIES_NIDORAN_M},
	{6, 9, SPECIES_FERROSEED},
	{7, 9, SPECIES_FERROSEED},
	{7, 9, SPECIES_NIDORAN_M},
	{6, 8, SPECIES_NIDORAN_M},
	{6, 8, SPECIES_BONSLY},
	{7, 9, SPECIES_NIDORAN_M},
	{7, 9, SPECIES_BONSLY},
};

const struct WildPokemon gRoute8_LandMons[] =
{
	{19, 23, SPECIES_BIBAREL},
	{18, 22, SPECIES_CROAGUNK},
	{18, 23, SPECIES_SHELLOS_EAST},
	{19, 22, SPECIES_SHELLOS_EAST},
	{19, 23, SPECIES_GOOMY},
	{19, 23, SPECIES_CASTFORM},
	{20, 23, SPECIES_SLOWPOKE},
	{19, 24, SPECIES_SLOWPOKE},
	{22, 25, SPECIES_SLIGGOO},
	{22, 25, SPECIES_GASTRODON_EAST},
	{20, 23, SPECIES_SLIGGOO},
	{23, 25, SPECIES_GASTRODON_EAST},
};

const struct WildPokemon gRoute8_WaterMons[] =
{
	{43, 46, SPECIES_WINGULL},
	{42, 48, SPECIES_BINACLE},
	{42, 46, SPECIES_SHELLDER},
	{43, 46, SPECIES_SHELLDER},
	{44, 48, SPECIES_SHELLDER},
};

const struct WildPokemon gRoute8_RockMons[] =
{
	{15, 25, SPECIES_SHUCKLE},
	{19, 24, SPECIES_ROGGENROLA},
	{19, 23, SPECIES_SHUCKLE},
	{25, 26, SPECIES_BOLDORE},
	{25, 27, SPECIES_BOLDORE},
};

const struct WildPokemon gRoute8_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_CHINCHOU},
	{20, 24, SPECIES_HORSEA},
	{20, 25, SPECIES_SHELLDER},
	{21, 25, SPECIES_BINACLE},
	{34, 37, SPECIES_LANTURN},
	{33, 36, SPECIES_SEADRA},
	{34, 38, SPECIES_BARBARACLE},
	{32, 37, SPECIES_SEADRA},
	{34, 38, SPECIES_BARBARACLE},
};

const struct WildPokemon gRoute9_LandMons[] =
{
	{25, 28, SPECIES_MR_MIME_G},
	{26, 29, SPECIES_MIENFOO},
	{26, 29, SPECIES_CRABRAWLER},
	{26, 29, SPECIES_MR_MIME_G},
	{25, 28, SPECIES_EMOLGA},
	{25, 28, SPECIES_NIDORINO},
	{25, 28, SPECIES_YAMPER},
	{25, 28, SPECIES_GRIMER_A},
	{26, 29, SPECIES_SNOM},
	{25, 28, SPECIES_GRIMER_A},
	{25, 28, SPECIES_SNOM},
	{26, 29, SPECIES_GRIMER_A},
};

const struct WildPokemon gRoute10_LandMons[] =
{
	{25, 28, SPECIES_ELGYEM},
	{26, 29, SPECIES_KIRLIA},
	{26, 29, SPECIES_CRABRAWLER},
	{26, 29, SPECIES_CRABRAWLER},
	{25, 28, SPECIES_MIENFOO},
	{25, 28, SPECIES_MIENFOO},
	{25, 28, SPECIES_MIENFOO},
	{25, 28, SPECIES_ELGYEM},
	{26, 29, SPECIES_CORVISQUIRE},
	{25, 28, SPECIES_ROCKRUFF},
	{25, 28, SPECIES_CORVISQUIRE},
	{26, 29, SPECIES_ROCKRUFF},
};

const struct WildPokemon gRoute10_WaterMons[] =
{
	{36, 43, SPECIES_CHINCHOU},
	{35, 40, SPECIES_MAGIKARP},
	{34, 43, SPECIES_CHINCHOU},
	{38, 43, SPECIES_HORSEA},
	{39, 40, SPECIES_HORSEA},
};

const struct WildPokemon gRoute10_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_CHINCHOU},
	{20, 25, SPECIES_MAGIKARP},
	{20, 25, SPECIES_CHINCHOU},
	{20, 25, SPECIES_CHINCHOU},
	{30, 40, SPECIES_GYARADOS},
	{30, 40, SPECIES_LANTURN},
	{30, 40, SPECIES_MAGIKARP},
	{30, 40, SPECIES_MAGIKARP},
	{30, 40, SPECIES_CHINCHOU},
};

const struct WildPokemon gRoute11South_LandMons[] =
{
	{27, 30, SPECIES_CUFANT},
	{26, 29, SPECIES_SCRAGGY},
	{27, 30, SPECIES_MUDBRAY},
	{28, 31, SPECIES_GOGOAT},
	{27, 30, SPECIES_FALINKS},
	{28, 31, SPECIES_LITLEO},
	{28, 31, SPECIES_GIBLE},
	{27, 30, SPECIES_HIPPOPOTAS},
	{28, 31, SPECIES_HOUNDOUR},
	{27, 30, SPECIES_HOUNDOUR},
	{28, 31, SPECIES_GABITE},
	{27, 30, SPECIES_JANGMO_O},
};

const struct WildPokemon gRoute11South_RockMons[] =
{
	{25, 35, SPECIES_CARKOL},
	{25, 30, SPECIES_LILEEP},
	{25, 30, SPECIES_LILEEP},
	{25, 30, SPECIES_LILEEP},
	{25, 30, SPECIES_LILEEP},
};

const struct WildPokemon gRoute12East_LandMons[] =
{
	{36, 39, SPECIES_COTTONEE},
	{35, 38, SPECIES_HERDIER},
	{35, 39, SPECIES_SWINUB},
	{36, 37, SPECIES_INKAY},
	{36, 38, SPECIES_SNEASEL},
	{36, 39, SPECIES_SNEASEL},
	{35, 38, SPECIES_EEVEE},
	{36, 39, SPECIES_EEVEE},
	{35, 37, SPECIES_SNORUNT},
	{36, 38, SPECIES_SNORUNT},
	{35, 38, SPECIES_SNORUNT},
	{36, 39, SPECIES_SNORUNT},
};

const struct WildPokemon gRoute12East_RockMons[] =
{
	{35, 40, SPECIES_CARKOL},
	{35, 40, SPECIES_BOLDORE},
	{35, 40, SPECIES_CARKOL},
	{35, 40, SPECIES_SHUCKLE},
	{35, 40, SPECIES_SHUCKLE},
};

const struct WildPokemon gRoute13_LandMons[] =
{
	{10, 12, SPECIES_FLETCHLING},
	{9, 13, SPECIES_HOUNDOUR},
	{9, 14, SPECIES_SIZZLIPEDE},
	{10, 13, SPECIES_SIZZLIPEDE},
	{9, 14, SPECIES_SALANDIT},
	{9, 13, SPECIES_ROLYCOLY},
	{10, 14, SPECIES_ROLYCOLY},
	{10, 13, SPECIES_ROGGENROLA},
	{15, 15, SPECIES_FLETCHINDER},
	{13, 15, SPECIES_HOUNDOUR},
	{13, 15, SPECIES_LARVESTA},
	{13, 16, SPECIES_LARVESTA},
};

const struct WildPokemon gRoute13_WaterMons[] =
{
	{28, 33, SPECIES_CORPHISH},
	{27, 34, SPECIES_CORPHISH},
	{30, 35, SPECIES_CORPHISH},
	{33, 35, SPECIES_CRAWDAUNT},
	{34, 36, SPECIES_CRAWDAUNT},
};

const struct WildPokemon gRoute13_RockMons[] =
{
	{18, 25, SPECIES_BONSLY},
	{20, 23, SPECIES_BONSLY},
	{20, 25, SPECIES_SHUCKLE},
	{18, 23, SPECIES_SHUCKLE},
	{20, 25, SPECIES_SHUCKLE},
};

const struct WildPokemon gRoute13_FishingMons[] =
{
	{10, 15, SPECIES_MAGIKARP},
	{8, 15, SPECIES_MAGIKARP},
	{20, 25, SPECIES_CORPHISH},
	{22, 25, SPECIES_MAGIKARP},
	{18, 24, SPECIES_MAGIKARP},
	{34, 40, SPECIES_GYARADOS},
	{36, 42, SPECIES_CRAWDAUNT},
	{36, 44, SPECIES_GYARADOS},
	{38, 42, SPECIES_CRAWDAUNT},
	{1, 70, SPECIES_MAGIKARP},
};

const struct WildPokemon gRoute14_LandMons[] =
{
	{43, 46, SPECIES_SHELLOS},
	{42, 45, SPECIES_SHELLOS_EAST},
	{43, 46, SPECIES_BIDOOF},
	{44, 46, SPECIES_BUNEARY},
	{43, 46, SPECIES_TRUMBEAK},
	{42, 45, SPECIES_TRUMBEAK},
	{43, 46, SPECIES_TOUCANNON},
	{42, 45, SPECIES_TOUCANNON},
	{42, 45, SPECIES_GASTRODON},
	{43, 46, SPECIES_GASTRODON_EAST},
	{44, 46, SPECIES_GASTRODON},
	{44, 46, SPECIES_GASTRODON_EAST},
};

const struct WildPokemon gRoute14_WaterMons[] =
{
	{41, 44, SPECIES_WINGULL},
	{42, 45, SPECIES_HORSEA},
	{41, 44, SPECIES_MAREANIE},
	{42, 45, SPECIES_PELIPPER},
	{43, 46, SPECIES_PELIPPER},
};

const struct WildPokemon gRoute14_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_BINACLE},
	{25, 40, SPECIES_MAGIKARP},
	{25, 40, SPECIES_BINACLE},
	{25, 40, SPECIES_BINACLE},
	{45, 55, SPECIES_MAGIKARP},
	{45, 55, SPECIES_BINACLE},
	{45, 55, SPECIES_BARBARACLE},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_BARBARACLE},
};

const struct WildPokemon gRoute15North_LandMons[] =
{
	{44, 47, SPECIES_MANKEY},
	{43, 46, SPECIES_VIGOROTH},
	{44, 47, SPECIES_SUNFLORA},
	{45, 47, SPECIES_TRUMBEAK},
	{44, 47, SPECIES_TRUMBEAK},
	{43, 46, SPECIES_FLOETTE_BLUE},
	{44, 47, SPECIES_EMOLGA},
	{43, 46, SPECIES_EMOLGA},
	{43, 46, SPECIES_SLOWBRO},
	{44, 47, SPECIES_TOUCANNON},
	{45, 47, SPECIES_SLOWBRO},
	{45, 47, SPECIES_TOUCANNON},
};

const struct WildPokemon gRoute15North_WaterMons[] =
{
	{42, 45, SPECIES_CARVANHA},
	{43, 46, SPECIES_SEADRA},
	{42, 45, SPECIES_LAPRAS},
	{43, 46, SPECIES_SHARPEDO},
	{44, 47, SPECIES_SHARPEDO},
};

const struct WildPokemon gRoute15North_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_SHELLDER},
	{25, 40, SPECIES_MAGIKARP},
	{25, 40, SPECIES_SHELLDER},
	{25, 40, SPECIES_SHELLDER},
	{45, 55, SPECIES_SHELLDER},
	{45, 55, SPECIES_DHELMISE},
	{45, 55, SPECIES_CLOYSTER},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_CLOYSTER},
};

const struct WildPokemon gRoute16_LandMons[] =
{
	{43, 46, SPECIES_SLOWPOKE},
	{42, 45, SPECIES_SLOWPOKE},
	{43, 46, SPECIES_SANDYGAST},
	{44, 46, SPECIES_SANDYGAST},
	{43, 46, SPECIES_SANDYGAST},
	{42, 45, SPECIES_RATICATE_A},
	{43, 46, SPECIES_TRAPINCH},
	{42, 45, SPECIES_TRAPINCH},
	{42, 45, SPECIES_PALOSSAND},
	{43, 46, SPECIES_SLOWBRO},
	{44, 46, SPECIES_SLOWBRO},
	{44, 46, SPECIES_PALOSSAND},
};

const struct WildPokemon gRoute16_WaterMons[] =
{
	{41, 44, SPECIES_FRILLISH},
	{42, 45, SPECIES_WINGULL},
	{41, 44, SPECIES_LAPRAS},
	{42, 45, SPECIES_JELLICENT},
	{43, 46, SPECIES_JELLICENT},
};

const struct WildPokemon gRoute16_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_MAREANIE},
	{25, 40, SPECIES_CORSOLA_G},
	{25, 40, SPECIES_MAREANIE},
	{25, 40, SPECIES_MAREANIE},
	{45, 55, SPECIES_DHELMISE},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_CORSOLA_G},
	{45, 55, SPECIES_CURSOLA},
	{45, 55, SPECIES_GYARADOS},
};

const struct WildPokemon gRoute17_LandMons[] =
{
	{2, 3, SPECIES_FLABEBE},
	{2, 4, SPECIES_FLETCHLING},
	{2, 3, SPECIES_RALTS},
	{3, 4, SPECIES_RALTS},
	{2, 3, SPECIES_FLETCHLING},
	{2, 4, SPECIES_CUTIEFLY},
	{2, 3, SPECIES_CUTIEFLY},
	{2, 3, SPECIES_GRUBBIN},
	{2, 4, SPECIES_GRUBBIN},
	{2, 4, SPECIES_FLABEBE_BLUE},
	{3, 3, SPECIES_GRUBBIN},
	{3, 3, SPECIES_FLABEBE_YELLOW},
};

const struct WildPokemon gRoute17_WaterMons[] =
{
	{5, 15, SPECIES_CHINCHOU},
	{5, 20, SPECIES_CHINCHOU},
	{20, 35, SPECIES_LANTURN},
	{10, 30, SPECIES_CHINCHOU},
	{10, 30, SPECIES_CHINCHOU},
};

const struct WildPokemon gRoute17_FishingMons[] =
{
	{3, 7, SPECIES_MAGIKARP},
	{4, 8, SPECIES_CORPHISH},
	{20, 25, SPECIES_CORPHISH},
	{20, 25, SPECIES_MAGIKARP},
	{19, 26, SPECIES_MAGIKARP},
	{35, 40, SPECIES_GYARADOS},
	{33, 41, SPECIES_CRAWDAUNT},
	{35, 40, SPECIES_SLOWPOKE},
	{36, 42, SPECIES_SLOWPOKE},
	{38, 44, SPECIES_SLOWBRO},
};

const struct WildPokemon gRoute18_LandMons[] =
{
	{43, 46, SPECIES_ROSELIA},
	{42, 45, SPECIES_SHROOMISH},
	{43, 46, SPECIES_FLOETTE_YELLOW},
	{44, 46, SPECIES_RIBOMBEE},
	{43, 46, SPECIES_COMFEY},
	{42, 45, SPECIES_MORELULL},
	{43, 46, SPECIES_BRELOOM},
	{42, 45, SPECIES_MORELULL},
	{42, 45, SPECIES_CUTIEFLY},
	{43, 46, SPECIES_FLABEBE_ORANGE},
	{44, 46, SPECIES_CUTIEFLY},
	{44, 46, SPECIES_FLABEBE_WHITE},
};

const struct WildPokemon gRoute18_WaterMons[] =
{
	{44, 48, SPECIES_FRILLISH},
	{45, 48, SPECIES_MAREANIE},
	{44, 48, SPECIES_FRILLISH},
	{45, 48, SPECIES_TOXAPEX},
	{44, 48, SPECIES_TOXAPEX},
};

const struct WildPokemon gRoute18_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_HORSEA},
	{25, 40, SPECIES_HORSEA},
	{25, 40, SPECIES_SEADRA},
	{25, 40, SPECIES_MAGIKARP},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_SEADRA},
	{45, 55, SPECIES_MAGIKARP},
	{45, 55, SPECIES_HORSEA},
	{45, 55, SPECIES_HORSEA},
};

const struct WildPokemon gRoute19_LandMons[] =
{
	{45, 48, SPECIES_PINCURCHIN},
	{45, 48, SPECIES_SHELLOS},
	{44, 47, SPECIES_SANDYGAST},
	{44, 48, SPECIES_CRABRAWLER},
	{46, 48, SPECIES_GASTRODON},
	{45, 48, SPECIES_SLOWPOKE},
	{46, 48, SPECIES_PALOSSAND},
	{45, 47, SPECIES_SLOWPOKE},
	{44, 47, SPECIES_WINGULL},
	{45, 47, SPECIES_WINGULL},
	{44, 48, SPECIES_WINGULL},
	{45, 48, SPECIES_WINGULL},
};

const struct WildPokemon gRoute19_WaterMons[] =
{
	{44, 47, SPECIES_HORSEA},
	{45, 47, SPECIES_FRILLISH},
	{44, 48, SPECIES_MAREANIE},
	{45, 48, SPECIES_MAREANIE},
	{46, 49, SPECIES_MAREANIE},
};

const struct WildPokemon gRoute19_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_HORSEA},
	{25, 40, SPECIES_MAGIKARP},
	{25, 40, SPECIES_HORSEA},
	{25, 40, SPECIES_HORSEA},
	{40, 50, SPECIES_SEADRA},
	{40, 50, SPECIES_MAGIKARP},
	{40, 50, SPECIES_MAREANIE},
	{40, 50, SPECIES_GYARADOS},
	{40, 50, SPECIES_TOXAPEX},
};

const struct WildPokemon gRoute21_LandMons[] =
{
	{47, 50, SPECIES_FALINKS},
	{48, 51, SPECIES_PRIMEAPE},
	{47, 50, SPECIES_GOGOAT},
	{48, 51, SPECIES_GOGOAT},
	{47, 50, SPECIES_MINIOR_SHIELD},
	{48, 51, SPECIES_VIBRAVA},
	{48, 51, SPECIES_PRIMEAPE},
	{47, 50, SPECIES_FALINKS},
	{48, 51, SPECIES_VIBRAVA},
	{49, 52, SPECIES_HELIOLISK},
	{48, 51, SPECIES_VIBRAVA},
	{49, 52, SPECIES_HELIOLISK},
};

const struct WildPokemon gRoute21_RockMons[] =
{
	{50, 55, SPECIES_CARBINK},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_GIGALITH},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
};

const struct WildPokemon gSecretPath_LandMons[] =
{
	{47, 50, SPECIES_FALINKS},
	{48, 51, SPECIES_PRIMEAPE},
	{47, 50, SPECIES_GOGOAT},
	{48, 51, SPECIES_GOGOAT},
	{47, 50, SPECIES_MINIOR_SHIELD},
	{48, 51, SPECIES_VIBRAVA},
	{48, 51, SPECIES_PRIMEAPE},
	{47, 50, SPECIES_FALINKS},
	{48, 51, SPECIES_VIBRAVA},
	{49, 52, SPECIES_HELIOLISK},
	{48, 51, SPECIES_VIBRAVA},
	{49, 52, SPECIES_HELIOLISK},
};

const struct WildPokemon gSecretPath_RockMons[] =
{
	{50, 55, SPECIES_CARBINK},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_GIGALITH},
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_BOLDORE},
};

const struct WildPokemon gRoute22_LandMons[] =
{
	{47, 50, SPECIES_SLOWPOKE},
	{47, 51, SPECIES_MIENFOO},
	{47, 50, SPECIES_GURDURR},
	{46, 51, SPECIES_SUNFLORA},
	{46, 51, SPECIES_SLOWBRO},
	{45, 51, SPECIES_MIENSHAO},
	{45, 51, SPECIES_SHROOMISH},
	{46, 50, SPECIES_SHROOMISH},
	{47, 51, SPECIES_BISHARP},
	{46, 50, SPECIES_BISHARP},
	{47, 52, SPECIES_BRELOOM},
	{47, 52, SPECIES_BRELOOM},
};

const struct WildPokemon gRoute22_WaterMons[] =
{
	{47, 50, SPECIES_CORPHISH},
	{48, 51, SPECIES_LANTURN},
	{47, 50, SPECIES_CRAWDAUNT},
	{48, 51, SPECIES_CRAWDAUNT},
	{48, 52, SPECIES_CRAWDAUNT},
};

const struct WildPokemon gRoute22_FishingMons[] =
{
	{5, 30, SPECIES_MAGIKARP},
	{5, 30, SPECIES_CORPHISH},
	{25, 40, SPECIES_CORPHISH},
	{25, 40, SPECIES_MAGIKARP},
	{25, 40, SPECIES_MAGIKARP},
	{45, 50, SPECIES_MAGIKARP},
	{45, 50, SPECIES_CRAWDAUNT},
	{45, 50, SPECIES_CORPHISH},
	{45, 50, SPECIES_GYARADOS},
	{45, 50, SPECIES_MAGIKARP},
};

const struct WildPokemon gRoute23_LandMons[] =
{
	{47, 51, SPECIES_SUNFLORA},
	{47, 52, SPECIES_THIEVUL},
	{48, 51, SPECIES_KROKOROK},
	{47, 52, SPECIES_KROKOROK},
	{47, 52, SPECIES_GASTRODON},
	{46, 52, SPECIES_SUNFLORA},
	{46, 52, SPECIES_RATICATE_A},
	{47, 51, SPECIES_RATICATE_A},
	{48, 52, SPECIES_RATICATE_A},
	{47, 51, SPECIES_SUNKERN},
	{48, 53, SPECIES_RATICATE_A},
	{48, 53, SPECIES_SUNKERN},
};

const struct WildPokemon gRoute23_WaterMons[] =
{
	{47, 51, SPECIES_HORSEA},
	{48, 50, SPECIES_FRILLISH},
	{46, 51, SPECIES_MAREANIE},
	{46, 51, SPECIES_MAREANIE},
	{48, 52, SPECIES_MAREANIE},
};

const struct WildPokemon gRoute23_FishingMons[] =
{
	{5, 30, SPECIES_MAGIKARP},
	{5, 30, SPECIES_HORSEA},
	{25, 35, SPECIES_MAGIKARP},
	{25, 35, SPECIES_HORSEA},
	{25, 35, SPECIES_HORSEA},
	{45, 55, SPECIES_SEADRA},
	{45, 55, SPECIES_MAGIKARP},
	{45, 55, SPECIES_MAREANIE},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_TOXAPEX},
};

const struct WildPokemon gRoute24_LandMons[] =
{
	{53, 56, SPECIES_KIRLIA},
	{53, 56, SPECIES_PAWNIARD},
	{54, 57, SPECIES_STOUTLAND},
	{54, 57, SPECIES_SUDOWOODO},
	{54, 58, SPECIES_BOLTUND},
	{54, 57, SPECIES_CORVIKNIGHT},
	{53, 56, SPECIES_TOGETIC},
	{54, 57, SPECIES_TOGETIC},
	{54, 57, SPECIES_LYCANROC},
	{54, 58, SPECIES_LUCARIO},
	{54, 58, SPECIES_CONKELDURR},
	{54, 58, SPECIES_LUCARIO},
};

const struct WildPokemon gRoute24_WaterMons[] =
{
	{52, 56, SPECIES_CHINCHOU},
	{55, 57, SPECIES_CHINCHOU},
	{55, 57, SPECIES_LANTURN},
	{57, 58, SPECIES_LANTURN},
	{56, 59, SPECIES_LANTURN},
};

const struct WildPokemon gRoute24_RockMons[] =
{
	{55, 60, SPECIES_BOLDORE},
	{55, 60, SPECIES_GIGALITH},
	{55, 60, SPECIES_SHUCKLE},
	{55, 60, SPECIES_SHUCKLE},
	{55, 60, SPECIES_SHUCKLE},
};

const struct WildPokemon gRoute24_FishingMons[] =
{
	{5, 20, SPECIES_MAGIKARP},
	{5, 20, SPECIES_CORPHISH},
	{30, 40, SPECIES_CORPHISH},
	{30, 40, SPECIES_MAGIKARP},
	{30, 40, SPECIES_CHINCHOU},
	{50, 60, SPECIES_GYARADOS},
	{50, 60, SPECIES_CRAWDAUNT},
	{50, 60, SPECIES_LANTURN},
	{50, 60, SPECIES_LANTURN},
	{50, 60, SPECIES_DRATINI},
};

const struct WildPokemon gDaimynCity_LandMons[] =
{
	{25, 27, SPECIES_YAMPER},
	{24, 28, SPECIES_GRUBBIN},
	{25, 28, SPECIES_BOLTUND},
	{24, 27, SPECIES_CHARJABUG},
	{25, 28, SPECIES_GRIMER_A},
	{25, 28, SPECIES_GURDURR},
	{24, 27, SPECIES_KOFFING_G},
	{25, 28, SPECIES_KOFFING_G},
	{24, 27, SPECIES_KLINK},
	{25, 28, SPECIES_KLINK},
	{24, 28, SPECIES_KLINK},
	{25, 28, SPECIES_KLINK},
};

const struct WildPokemon gHeleoCity_LandMons[] =
{
	{18, 21, SPECIES_BELLSPROUT}, // 20
	{18, 21, SPECIES_ESPURR}, // 20
	{19, 22, SPECIES_BELLSPROUT}, // 10
	{18, 22, SPECIES_BELLSPROUT}, // 10
	{19, 22, SPECIES_ESPURR}, // 10
	{18, 22, SPECIES_ESPURR}, // 10
	{18, 21, SPECIES_CHINGLING}, // 5
	{19, 22, SPECIES_CHINGLING}, // 5
	{18, 22, SPECIES_CHINGLING}, // 4
	{19, 21, SPECIES_CHINGLING}, // 4
	{20, 22, SPECIES_CHINGLING}, // 1
	{20, 23, SPECIES_CHINGLING}, // 1
};

const struct WildPokemon gLaplazTown_FishingMons[] =
{
	{5, 10, SPECIES_CHINCHOU},
	{4, 8, SPECIES_CORPHISH},
	{25, 30, SPECIES_CORPHISH},
	{25, 30, SPECIES_CHINCHOU},
	{30, 35, SPECIES_LANTURN},
	{40, 45, SPECIES_LANTURN},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_CRAWDAUNT},
	{40, 45, SPECIES_LANTURN},
};

const struct WildPokemon gRoute17Cave1fBackRoom_LandMons[] =
{
	{43, 45, SPECIES_DRILBUR},
	{42, 45, SPECIES_GOLBAT},
	{43, 46, SPECIES_EXCADRILL},
	{43, 45, SPECIES_GOLBAT},
	{42, 46, SPECIES_BOLDORE},
	{43, 45, SPECIES_SUDOWOODO},
	{44, 47, SPECIES_GOLBAT},
	{46, 48, SPECIES_NOIBAT},
	{45, 47, SPECIES_NOIBAT},
	{45, 47, SPECIES_NOIBAT},
	{48, 50, SPECIES_NOIVERN},
	{48, 50, SPECIES_NOIVERN},
};

const struct WildPokemon gRoute17CaveB1f_LandMons[] =
{
	{43, 45, SPECIES_DRILBUR},
	{42, 45, SPECIES_GOLBAT},
	{43, 46, SPECIES_EXCADRILL},
	{43, 45, SPECIES_GOLBAT},
	{42, 46, SPECIES_BOLDORE},
	{43, 45, SPECIES_SUDOWOODO},
	{44, 47, SPECIES_GOLBAT},
	{46, 48, SPECIES_NOIBAT},
	{45, 47, SPECIES_NOIBAT},
	{45, 47, SPECIES_NOIBAT},
	{48, 50, SPECIES_NOIVERN},
	{48, 50, SPECIES_NOIVERN},
};

const struct WildPokemon gRoute17CaveB1f_RockMons[] =
{
	{38, 48, SPECIES_BOLDORE},
	{38, 48, SPECIES_ROGGENROLA},
	{38, 48, SPECIES_ROGGENROLA},
	{38, 48, SPECIES_GIGALITH},
	{38, 48, SPECIES_GIGALITH},
};

const struct WildPokemon gDaimynFactoryInterior_LandMons[] =
{
	{51, 56, SPECIES_TOXEL},
	{51, 56, SPECIES_KLINK},
	{52, 57, SPECIES_MAWILE},
	{52, 57, SPECIES_KOFFING_G},
	{52, 57, SPECIES_KLANG},
	{51, 56, SPECIES_KOFFING_G},
	{51, 56, SPECIES_GRIMER_A},
	{51, 56, SPECIES_WEEZING_G},
	{52, 58, SPECIES_KLINKLANG},
	{52, 58, SPECIES_TOXTRICITY},
	{52, 58, SPECIES_KLINKLANG},
	{52, 58, SPECIES_TOXTRICITY},
};

const struct WildPokemon gUteyanRuinsChamber1_LandMons[] =
{
	{53, 56, SPECIES_YAMASK_G},
	{53, 56, SPECIES_YAMASK_G},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 58, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_MIMIKYU},
	{53, 56, SPECIES_MIMIKYU},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
	{54, 58, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
};

const struct WildPokemon gUteyanRuinsChamber2_LandMons[] =
{
	{53, 56, SPECIES_YAMASK_G},
	{53, 56, SPECIES_YAMASK_G},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 58, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_MIMIKYU},
	{53, 56, SPECIES_MIMIKYU},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
	{54, 58, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
};

const struct WildPokemon gUteyanRuinsChamber3_LandMons[] =
{
	{53, 56, SPECIES_YAMASK_G},
	{53, 56, SPECIES_YAMASK_G},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 58, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_MIMIKYU},
	{53, 56, SPECIES_MIMIKYU},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
	{54, 58, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
};

const struct WildPokemon gUteyanRuinsChamber4_LandMons[] =
{
	{53, 56, SPECIES_YAMASK_G},
	{53, 56, SPECIES_YAMASK_G},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 58, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_MIMIKYU},
	{53, 56, SPECIES_MIMIKYU},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
	{54, 58, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
};

const struct WildPokemon gUteyanRuinsChamber5_LandMons[] =
{
	{53, 56, SPECIES_YAMASK_G},
	{53, 56, SPECIES_YAMASK_G},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_WOBBUFFET},
	{54, 58, SPECIES_WOBBUFFET},
	{54, 57, SPECIES_MIMIKYU},
	{53, 56, SPECIES_MIMIKYU},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 57, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
	{54, 58, SPECIES_RUNERIGUS},
	{54, 58, SPECIES_CARBINK},
};

const struct WildPokemon gRubarrDesertB2f_LandMons[] =
{
	{49, 54, SPECIES_GOLBAT},
	{49, 54, SPECIES_VIBRAVA},
	{50, 55, SPECIES_KROKOROK},
	{50, 55, SPECIES_GOLBAT},
	{50, 55, SPECIES_NOIBAT},
	{49, 54, SPECIES_EXCADRILL},
	{49, 54, SPECIES_VIBRAVA},
	{49, 54, SPECIES_FLYGON},
	{50, 56, SPECIES_KROOKODILE},
	{50, 56, SPECIES_VIBRAVA},
	{50, 56, SPECIES_NOIVERN},
	{50, 56, SPECIES_KROOKODILE},
};

const struct WildPokemon gRubarrDesertB2f_RockMons[] =
{
	{50, 55, SPECIES_BOLDORE},
	{50, 55, SPECIES_CARKOL},
	{50, 55, SPECIES_SHUCKLE},
	{50, 55, SPECIES_COALOSSAL},
	{50, 55, SPECIES_GIGALITH},
};

const struct WildPokemon gRhodanziCity_WaterMons[] =
{
	{5, 15, SPECIES_CHINCHOU},
	{5, 20, SPECIES_CHINCHOU},
	{20, 35, SPECIES_LANTURN},
	{10, 30, SPECIES_CHINCHOU},
	{10, 30, SPECIES_CHINCHOU},
};

const struct WildPokemon gRhodanziCity_FishingMons[] =
{
	{3, 7, SPECIES_MAGIKARP},
	{4, 8, SPECIES_CORPHISH},
	{20, 25, SPECIES_CORPHISH},
	{20, 25, SPECIES_MAGIKARP},
	{19, 26, SPECIES_MAGIKARP},
	{35, 40, SPECIES_GYARADOS},
	{33, 41, SPECIES_CRAWDAUNT},
	{35, 40, SPECIES_SLOWPOKE},
	{36, 42, SPECIES_SLOWPOKE},
	{38, 44, SPECIES_SLOWBRO},
};

const struct WildPokemon gRoute17Cave1f_LandMons[] =
{
	{3, 4, SPECIES_DRILBUR},
	{3, 3, SPECIES_DRILBUR},
	{2, 3, SPECIES_ZUBAT},
	{3, 3, SPECIES_ZUBAT},
	{2, 4, SPECIES_ROGGENROLA},
	{3, 4, SPECIES_BONSLY},
	{2, 4, SPECIES_ZUBAT},
	{3, 4, SPECIES_NOIBAT},
	{3, 4, SPECIES_ZUBAT},
	{3, 4, SPECIES_ROGGENROLA},
	{2, 4, SPECIES_ZUBAT},
	{2, 4, SPECIES_ROGGENROLA},
};

const struct WildPokemon gRoute17Cave1f_WaterMons[] =
{
	{5, 15, SPECIES_CHINCHOU},
	{5, 20, SPECIES_CHINCHOU},
	{20, 35, SPECIES_LANTURN},
	{20, 30, SPECIES_CHINCHOU},
	{10, 30, SPECIES_CHINCHOU},
};

const struct WildPokemon gRoute17Cave1f_RockMons[] =
{
	{35, 45, SPECIES_BOLDORE},
	{35, 45, SPECIES_ROGGENROLA},
	{35, 45, SPECIES_ROGGENROLA},
	{35, 45, SPECIES_ROGGENROLA},
	{35, 45, SPECIES_ROGGENROLA},
};

const struct WildPokemon gRoute17Cave1f_FishingMons[] =
{
	{8, 10, SPECIES_MAGIKARP},
	{8, 11, SPECIES_MAGIKARP},
	{25, 35, SPECIES_HORSEA},
	{25, 35, SPECIES_HORSEA},
	{25, 35, SPECIES_BINACLE},
	{40, 50, SPECIES_MAGIKARP},
	{40, 50, SPECIES_BINACLE},
	{40, 50, SPECIES_BINACLE},
	{40, 50, SPECIES_SEADRA},
	{40, 50, SPECIES_SEADRA},
};

const struct WildPokemon gHeleoRanchExterior_LandMons[] =
{
	{15, 18, SPECIES_MAREEP},
	{15, 18, SPECIES_SKIDDO},
	{16, 19, SPECIES_EEVEE},
	{16, 18, SPECIES_HERDIER},
	{16, 18, SPECIES_RIOLU},
	{16, 18, SPECIES_PIKACHU},
	{15, 17, SPECIES_ROCKRUFF},
	{13, 16, SPECIES_TOGEPI},
	{15, 18, SPECIES_FLAAFFY},
	{15, 18, SPECIES_CUTIEFLY},
	{16, 19, SPECIES_HAPPINY},
	{15, 18, SPECIES_HAPPINY},
};

const struct WildPokemon gHeleoRanchExterior_WaterMons[] =
{
	{5, 15, SPECIES_CORPHISH},
	{5, 20, SPECIES_CORPHISH},
	{30, 35, SPECIES_CRAWDAUNT},
	{10, 30, SPECIES_CORPHISH},
	{10, 30, SPECIES_CHINCHOU},
};

const struct WildPokemon gHeleoRanchExterior_FishingMons[] =
{
	{3, 7, SPECIES_MAGIKARP},
	{4, 8, SPECIES_CORPHISH},
	{20, 25, SPECIES_CORPHISH},
	{20, 25, SPECIES_MAGIKARP},
	{19, 26, SPECIES_MAGIKARP},
	{35, 40, SPECIES_GYARADOS},
	{33, 41, SPECIES_CRAWDAUNT},
	{35, 40, SPECIES_SLOWPOKE},
	{36, 42, SPECIES_SLOWPOKE},
	{38, 44, SPECIES_SLOWBRO},
};

const struct WildPokemon gForgottenManseTunnel_LandMons[] =
{
	{19, 23, SPECIES_NOIBAT},
	{18, 22, SPECIES_DRILBUR},
	{18, 22, SPECIES_NOIBAT},
	{19, 23, SPECIES_DRILBUR},
	{18, 22, SPECIES_MISDREAVUS},
	{19, 23, SPECIES_MISDREAVUS},
	{20, 24, SPECIES_MISDREAVUS},
	{20, 24, SPECIES_MISDREAVUS},
	{20, 24, SPECIES_DRILBUR},
	{20, 24, SPECIES_NOIBAT},
	{20, 24, SPECIES_DRILBUR},
	{20, 24, SPECIES_NOIBAT},
};

const struct WildPokemon gForgottenManseTunnel_FishingMons[] =
{
	{5, 15, SPECIES_MAGIKARP},
	{5, 15, SPECIES_MAGIKARP},
	{20, 24, SPECIES_CORSOLA_G},
	{19, 23, SPECIES_CORSOLA_G},
	{18, 24, SPECIES_MAGIKARP},
	{38, 39, SPECIES_CURSOLA},
	{33, 38, SPECIES_CORSOLA_G},
	{38, 40, SPECIES_CURSOLA},
	{35, 39, SPECIES_CORSOLA_G},
	{36, 39, SPECIES_CORSOLA_G},
};

const struct WildPokemon gForgottenManse1f_LandMons[] =
{
	{22, 25, SPECIES_MISDREAVUS},
	{21, 26, SPECIES_DUSKULL},
	{21, 25, SPECIES_RATTATA_A},
	{22, 25, SPECIES_DUSKULL},
	{21, 26, SPECIES_MISDREAVUS},
	{22, 26, SPECIES_MIMIKYU},
	{22, 25, SPECIES_ROTOM},
	{21, 24, SPECIES_RATICATE_A},
	{21, 25, SPECIES_YAMASK},
	{22, 26, SPECIES_SABLEYE},
	{23, 25, SPECIES_YAMASK},
	{23, 25, SPECIES_SABLEYE},
};

const struct WildPokemon gForgottenManse2f_LandMons[] =
{
	{22, 25, SPECIES_MISDREAVUS},
	{21, 26, SPECIES_DUSKULL},
	{21, 25, SPECIES_RATTATA_A},
	{22, 25, SPECIES_DUSKULL},
	{21, 26, SPECIES_MISDREAVUS},
	{22, 26, SPECIES_MIMIKYU},
	{22, 25, SPECIES_ROTOM},
	{21, 24, SPECIES_RATTATA_A},
	{21, 25, SPECIES_YAMASK},
	{22, 26, SPECIES_SABLEYE},
	{23, 25, SPECIES_YAMASK},
	{23, 25, SPECIES_SABLEYE},
};

const struct WildPokemon gForgottenManseBasement_LandMons[] =
{
	{22, 25, SPECIES_MISDREAVUS},
	{21, 26, SPECIES_DUSKULL},
	{21, 25, SPECIES_RATTATA_A},
	{22, 25, SPECIES_DUSKULL},
	{21, 26, SPECIES_MISDREAVUS},
	{22, 26, SPECIES_MIMIKYU},
	{22, 25, SPECIES_ROTOM},
	{21, 24, SPECIES_RATTATA_A},
	{21, 25, SPECIES_YAMASK},
	{22, 26, SPECIES_SABLEYE},
	{23, 25, SPECIES_YAMASK},
	{23, 25, SPECIES_SABLEYE},
};

const struct WildPokemon gForgottenManseExterior_LandMons[] =
{
	{19, 23, SPECIES_YAMASK},
	{19, 23, SPECIES_PHANTUMP},
	{19, 23, SPECIES_HATENNA},
	{20, 24, SPECIES_HATENNA},
	{19, 25, SPECIES_HATENNA},
	{19, 24, SPECIES_RATTATA_A},
	{20, 24, SPECIES_YAMASK},
	{20, 24, SPECIES_PHANTUMP},
	{20, 24, SPECIES_RATICATE_A},
	{20, 23, SPECIES_SHEDINJA},
	{20, 25, SPECIES_RATICATE_A},
	{20, 24, SPECIES_SHEDINJA},
};

const struct WildPokemon gDaimynCityFactory_LandMons[] =
{
	{27, 29, SPECIES_TOXEL},
	{26, 30, SPECIES_KLINK},
	{27, 30, SPECIES_KOFFING_G},
	{26, 29, SPECIES_CHARJABUG},
	{27, 30, SPECIES_GRIMER_A},
	{26, 30, SPECIES_GURDURR},
	{26, 29, SPECIES_KOFFING_G},
	{27, 30, SPECIES_KOFFING_G},
	{26, 29, SPECIES_MAWILE},
	{27, 30, SPECIES_MAWILE},
	{26, 30, SPECIES_MAWILE},
	{27, 30, SPECIES_MAWILE},
};

const struct WildPokemon gDaimynCityFactory_RockMons[] =
{
	{25, 30, SPECIES_BOLDORE},
	{24, 29, SPECIES_KLINK},
	{24, 28, SPECIES_KLINK},
	{25, 30, SPECIES_SHUCKLE},
	{26, 29, SPECIES_SHUCKLE},
};

const struct WildPokemon gRoute10Cave_LandMons[] =
{
	{25, 28, SPECIES_ZUBAT},
	{26, 29, SPECIES_ZUBAT},
	{26, 29, SPECIES_ROCKRUFF},
	{26, 29, SPECIES_ROCKRUFF},
	{26, 29, SPECIES_ROCKRUFF},
	{25, 28, SPECIES_GOLBAT},
	{25, 28, SPECIES_LYCANROC},
	{25, 28, SPECIES_GOLBAT},
	{26, 29, SPECIES_GOLBAT},
	{25, 28, SPECIES_LYCANROC},
	{25, 28, SPECIES_LYCANROC},
	{26, 29, SPECIES_GOLBAT},
};

const struct WildPokemon gRoute10Cave_RockMons[] =
{
	{22, 28, SPECIES_SHUCKLE},
	{21, 27, SPECIES_CARBINK},
	{25, 30, SPECIES_BOLDORE},
	{25, 30, SPECIES_BOLDORE},
	{25, 30, SPECIES_BOLDORE},
};

const struct WildPokemon gRoute18Cave_LandMons[] =
{
	{40, 47, SPECIES_TYRUNT},
	{40, 47, SPECIES_SHIELDON},
	{40, 47, SPECIES_LILEEP},
	{40, 47, SPECIES_LILEEP},
	{40, 47, SPECIES_AMAURA},
	{40, 47, SPECIES_AMAURA},
	{40, 47, SPECIES_YAMASK_G},
	{40, 47, SPECIES_YAMASK_G},
	{40, 47, SPECIES_YAMASK_G},
	{40, 47, SPECIES_YAMASK_G},
	{40, 47, SPECIES_YAMASK_G},
	{40, 47, SPECIES_YAMASK_G},
};

const struct WildPokemon gRoute18Cave_RockMons[] =
{
	{35, 48, SPECIES_ROLYCOLY},
	{35, 48, SPECIES_CARKOL},
	{35, 48, SPECIES_CARBINK},
	{35, 48, SPECIES_CARBINK},
	{35, 48, SPECIES_CARBINK},
};

const struct WildPokemon gRoute13Cave1f_LandMons[] =
{
	{43, 46, SPECIES_DRILBUR},
	{42, 45, SPECIES_GOLBAT},
	{43, 46, SPECIES_ZUBAT},
	{44, 46, SPECIES_NOIBAT},
	{43, 46, SPECIES_NOIBAT},
	{42, 45, SPECIES_NOIBAT},
	{43, 46, SPECIES_EXCADRILL},
	{42, 45, SPECIES_EXCADRILL},
	{42, 45, SPECIES_ZUBAT},
	{43, 46, SPECIES_GOLBAT},
	{44, 46, SPECIES_GOLBAT},
	{44, 46, SPECIES_NOIVERN},
};

const struct WildPokemon gRoute13Cave1f_WaterMons[] =
{
	{44, 48, SPECIES_HORSEA},
	{45, 49, SPECIES_SEADRA},
	{44, 48, SPECIES_SEADRA},
	{45, 48, SPECIES_HORSEA},
	{44, 48, SPECIES_HORSEA},
};

const struct WildPokemon gRoute13Cave1f_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_CHINCHOU},
	{25, 48, SPECIES_MAGIKARP},
	{25, 48, SPECIES_LANTURN},
	{25, 48, SPECIES_LANTURN},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_LANTURN},
	{45, 55, SPECIES_MAGIKARP},
	{45, 55, SPECIES_CHINCHOU},
	{45, 55, SPECIES_CHINCHOU},
};

const struct WildPokemon gRoute13CaveB1f_LandMons[] =
{
	{43, 46, SPECIES_SNORUNT},
	{42, 45, SPECIES_GLALIE},
	{43, 46, SPECIES_CUBCHOO},
	{44, 46, SPECIES_BEARTIC},
	{43, 46, SPECIES_GLALIE},
	{42, 45, SPECIES_GLALIE},
	{43, 46, SPECIES_BEARTIC},
	{42, 45, SPECIES_BEARTIC},
	{42, 45, SPECIES_AMAURA},
	{43, 46, SPECIES_AMAURA},
	{44, 46, SPECIES_AURORUS},
	{44, 46, SPECIES_AURORUS},
};

const struct WildPokemon gRoute13CaveB1f_RockMons[] =
{
	{40, 50, SPECIES_SHUCKLE},
	{40, 50, SPECIES_CARBINK},
	{40, 50, SPECIES_MINIOR_SHIELD},
	{40, 50, SPECIES_MINIOR_SHIELD},
	{40, 50, SPECIES_MINIOR_SHIELD},
};

const struct WildPokemon gRoute13CaveB2f_LandMons[] =
{
	{43, 46, SPECIES_SNORUNT},
	{42, 45, SPECIES_GLALIE},
	{43, 46, SPECIES_CUBCHOO},
	{44, 46, SPECIES_BEARTIC},
	{43, 46, SPECIES_GLALIE},
	{42, 45, SPECIES_GLALIE},
	{43, 46, SPECIES_BEARTIC},
	{42, 45, SPECIES_BEARTIC},
	{42, 45, SPECIES_AMAURA},
	{43, 46, SPECIES_AMAURA},
	{44, 46, SPECIES_AURORUS},
	{44, 46, SPECIES_AURORUS},
};

const struct WildPokemon gRoute13CaveB2f_RockMons[] =
{
	{40, 50, SPECIES_SHUCKLE},
	{40, 50, SPECIES_CARBINK},
	{40, 50, SPECIES_MINIOR_SHIELD},
	{40, 50, SPECIES_MINIOR_SHIELD},
	{40, 50, SPECIES_MINIOR_SHIELD},
};

const struct WildPokemon gRoute15South_LandMons[] =
{
	{44, 47, SPECIES_MANKEY},
	{43, 46, SPECIES_VIGOROTH},
	{44, 47, SPECIES_SUNFLORA},
	{45, 47, SPECIES_TRUMBEAK},
	{44, 47, SPECIES_TRUMBEAK},
	{43, 46, SPECIES_FLOETTE_BLUE},
	{44, 47, SPECIES_EMOLGA},
	{43, 46, SPECIES_EMOLGA},
	{43, 46, SPECIES_SLOWBRO},
	{44, 47, SPECIES_TOUCANNON},
	{45, 47, SPECIES_SLOWBRO},
	{45, 47, SPECIES_TOUCANNON},
};

const struct WildPokemon gRoute15South_WaterMons[] =
{
	{42, 45, SPECIES_CARVANHA},
	{43, 46, SPECIES_SEADRA},
	{42, 45, SPECIES_LAPRAS},
	{43, 46, SPECIES_SHARPEDO},
	{44, 47, SPECIES_SHARPEDO},
};

const struct WildPokemon gRoute15South_FishingMons[] =
{
	{5, 40, SPECIES_MAGIKARP},
	{5, 40, SPECIES_SHELLDER},
	{25, 40, SPECIES_MAGIKARP},
	{25, 40, SPECIES_SHELLDER},
	{25, 40, SPECIES_SHELLDER},
	{45, 55, SPECIES_SHELLDER},
	{45, 55, SPECIES_DHELMISE},
	{45, 55, SPECIES_CLOYSTER},
	{45, 55, SPECIES_GYARADOS},
	{45, 55, SPECIES_CLOYSTER},
};

// Ultra Space areas
const struct WildPokemon gUltraGlade_LandMons[] =
{
	{49, 52, SPECIES_LEDYBA}, // 20
	{50, 53, SPECIES_PARAS}, // 20
	{49, 52, SPECIES_BURMY}, // 10
	{49, 52, SPECIES_SCATTERBUG}, // 10
	{49, 52, SPECIES_VOLBEAT}, // 10
	{50, 53, SPECIES_STANTLER}, // 10
	{50, 53, SPECIES_KARRABLAST}, // 5
	{49, 52, SPECIES_KOMALA}, // 5
	{50, 53, SPECIES_VIVILLON}, // 4
	{49, 52, SPECIES_PARAS}, // 4
	{50, 53, SPECIES_BURMY}, // 1
	{50, 53, SPECIES_SCATTERBUG}, // 1
};

const struct WildPokemon gUltraCrevice_LandMons[] =
{
	{49, 52, SPECIES_DUNSPARCE}, // 20
	{50, 53, SPECIES_BRONZOR}, // 20
	{49, 52, SPECIES_LUNATONE}, // 10
	{49, 52, SPECIES_DRACOZOLT}, // 10
	{49, 52, SPECIES_UNOWN}, // 10
	{50, 53, SPECIES_BRONZOR}, // 10
	{50, 53, SPECIES_LUNATONE}, // 5
	{49, 52, SPECIES_DRACOZOLT}, // 5
	{50, 53, SPECIES_DUNSPARCE}, // 4
	{49, 52, SPECIES_UNOWN}, // 4
	{50, 53, SPECIES_LUNATONE}, // 1
	{50, 53, SPECIES_DRACOZOLT}, // 1
};

const struct WildPokemon gUltraCrevice_WaterMons[] =
{
	{49, 52, SPECIES_OMANYTE}, // 60
	{50, 53, SPECIES_TIRTOUGA}, // 30
	{50, 52, SPECIES_OMANYTE}, // 5
	{50, 53, SPECIES_TIRTOUGA}, // 4
	{50, 55, SPECIES_TIRTOUGA}, // 1
};

const struct WildPokemon gUltraCrevice_FishingMons[] =
{
	{48, 51, SPECIES_OMANYTE}, // 70
	{48, 51, SPECIES_TIRTOUGA}, // 30
	{49, 52, SPECIES_OMANYTE}, // 60
	{49, 52, SPECIES_TIRTOUGA}, // 20
	{49, 52, SPECIES_OMANYTE}, // 20
	{49, 53, SPECIES_OMANYTE}, // 40
	{50, 53, SPECIES_TIRTOUGA}, // 40
	{50, 54, SPECIES_OMASTAR}, // 15
	{50, 55, SPECIES_CARRACOSTA}, // 4
	{50, 55, SPECIES_CARRACOSTA}, // 1
};

const struct WildPokemon gUltraArchipelago_WaterMons[] =
{
	{49, 52, SPECIES_TENTACOOL}, // 60
	{50, 53, SPECIES_MANTINE}, // 30
	{50, 52, SPECIES_PYUKUMUKU}, // 5
	{50, 53, SPECIES_LUVDISC}, // 4
	{50, 55, SPECIES_REMORAID}, // 1
};

const struct WildPokemon gUltraArchipelago_FishingMons[] =
{
	{48, 51, SPECIES_REMORAID}, // 70
	{48, 51, SPECIES_LUVDISC}, // 30
	{49, 52, SPECIES_REMORAID}, // 60
	{49, 52, SPECIES_LUVDISC}, // 20
	{49, 52, SPECIES_ARROKUDA}, // 20
	{49, 53, SPECIES_REMORAID}, // 40
	{50, 53, SPECIES_LUVDISC}, // 40
	{50, 54, SPECIES_BARRASKEWDA}, // 15
	{50, 55, SPECIES_TENTACOOL}, // 4
	{50, 55, SPECIES_OCTILLERY}, // 1
};

const struct WildPokemon gUltraCity_LandMons[] =
{
	{49, 52, SPECIES_PIDOVE}, // 20
	{50, 53, SPECIES_SKITTY}, // 20
	{49, 52, SPECIES_GLAMEOW}, // 10
	{49, 52, SPECIES_DROWZEE}, // 10
	{49, 52, SPECIES_FURFROU}, // 10
	{50, 53, SPECIES_PLUSLE}, // 10
	{50, 53, SPECIES_TRANQUILL}, // 5
	{49, 52, SPECIES_SKITTY}, // 5
	{50, 53, SPECIES_GLAMEOW}, // 4
	{49, 52, SPECIES_DROWZEE}, // 4
	{50, 53, SPECIES_FURFROU}, // 1
	{50, 53, SPECIES_PLUSLE}, // 1
};

const struct WildPokemon gUltraMeadow_LandMons[] =
{
	{49, 52, SPECIES_PATRAT}, // 20
	{50, 53, SPECIES_POOCHYENA}, // 20
	{49, 52, SPECIES_SKWOVET}, // 10
	{49, 52, SPECIES_DODUO}, // 10
	{49, 52, SPECIES_GOSSIFLEUR}, // 10
	{50, 53, SPECIES_JIGGLYPUFF}, // 10
	{50, 53, SPECIES_NIDORAN_F}, // 5
	{49, 52, SPECIES_TAUROS}, // 5
	{50, 53, SPECIES_PATRAT}, // 4
	{49, 52, SPECIES_POOCHYENA}, // 4
	{50, 53, SPECIES_SKWOVET}, // 1
	{50, 53, SPECIES_DODUO}, // 1
};

const struct WildPokemon gUltraMarsh_LandMons[] =
{
	{49, 52, SPECIES_LOTAD}, // 20
	{50, 53, SPECIES_PSYDUCK}, // 20
	{49, 52, SPECIES_LOTAD}, // 10
	{49, 52, SPECIES_PSYDUCK}, // 10
	{49, 52, SPECIES_LOMBRE}, // 10
	{50, 53, SPECIES_PSYDUCK}, // 10
	{50, 53, SPECIES_LOMBRE}, // 5
	{49, 52, SPECIES_GOLDUCK}, // 5
	{50, 53, SPECIES_LUDICOLO}, // 4
	{49, 52, SPECIES_GOLDUCK}, // 4
	{50, 53, SPECIES_LUDICOLO}, // 1
	{50, 53, SPECIES_GOLDUCK}, // 1
};

const struct WildPokemon gUltraMarsh_WaterMons[] =
{
	{49, 52, SPECIES_PSYDUCK}, // 60
	{50, 53, SPECIES_LOTAD}, // 30
	{50, 52, SPECIES_FINNEON}, // 5
	{50, 53, SPECIES_BASCULIN_RED}, // 4
	{50, 55, SPECIES_BASCULIN_BLUE}, // 1
};

const struct WildPokemon gUltraMarsh_FishingMons[] =
{
	{48, 51, SPECIES_BASCULIN_RED}, // 70
	{48, 51, SPECIES_BASCULIN_BLUE}, // 30
	{49, 52, SPECIES_BASCULIN_RED}, // 60
	{49, 52, SPECIES_BASCULIN_BLUE}, // 20
	{49, 52, SPECIES_FINNEON}, // 20
	{49, 53, SPECIES_BASCULIN_RED}, // 40
	{50, 53, SPECIES_BASCULIN_BLUE}, // 40
	{50, 54, SPECIES_BASCULIN_H}, // 15
	{50, 55, SPECIES_FINNEON}, // 4
	{50, 55, SPECIES_BASCULIN_H}, // 1
};

const struct WildPokemon gUltraBadlands_LandMons[] =
{
	{49, 52, SPECIES_SPEAROW}, // 20
	{50, 53, SPECIES_TEDDIURSA}, // 20
	{49, 52, SPECIES_THROH}, // 10
	{49, 52, SPECIES_SIGILYPH}, // 10
	{49, 52, SPECIES_SPEAROW}, // 10
	{50, 53, SPECIES_TEDDIURSA}, // 10
	{50, 53, SPECIES_THROH}, // 5
	{49, 52, SPECIES_SIGILYPH}, // 5
	{50, 53, SPECIES_FEAROW}, // 4
	{49, 52, SPECIES_URSARING}, // 4
	{50, 53, SPECIES_THROH}, // 1
	{50, 53, SPECIES_SIGILYPH}, // 1
};

const struct WildPokemonInfo gVarisiForest_LandMonsInfo = {14, gVarisiForest_LandMons};
const struct WildPokemonInfo gRubarrDesert_LandMonsInfo = {21, gRubarrDesert_LandMons};
const struct WildPokemonInfo gRubarrDesert_WaterMonsInfo = {50, gRubarrDesert_WaterMons};
const struct WildPokemonInfo gRubarrDesert_FishingMonsInfo = {20, gRubarrDesert_FishingMons};
const struct WildPokemonInfo gRubarrDesertB1f_LandMonsInfo = {5, gRubarrDesertB1f_LandMons};
const struct WildPokemonInfo gRubarrDesertB1f_RockMonsInfo = {50, gRubarrDesertB1f_RockMons};
const struct WildPokemonInfo gRubarrDesertConnectingRooms_LandMonsInfo = {5, gRubarrDesertConnectingRooms_LandMons};
const struct WildPokemonInfo gRubarrDesertConnectingRooms_RockMonsInfo = {50, gRubarrDesertConnectingRooms_RockMons};
const struct WildPokemonInfo gTormaCaveB1f_LandMonsInfo = {3, gTormaCaveB1f_LandMons};
const struct WildPokemonInfo gTormaCaveB1f_WaterMonsInfo = {13, gTormaCaveB1f_WaterMons};
const struct WildPokemonInfo gTormaCaveB1f_RockMonsInfo = {50, gTormaCaveB1f_RockMons};
const struct WildPokemonInfo gTormaCaveB1f_FishingMonsInfo = {20, gTormaCaveB1f_FishingMons};
const struct WildPokemonInfo gLakeLaplaz_LandMonsInfo = {21, gLakeLaplaz_LandMons};
const struct WildPokemonInfo gLakeLaplaz_WaterMonsInfo = {1, gLakeLaplaz_WaterMons};
const struct WildPokemonInfo gLakeLaplaz_FishingMonsInfo = {20, gLakeLaplaz_FishingMons};
const struct WildPokemonInfo gPeradonForestNorth_LandMonsInfo = {5, gPeradonForestNorth_LandMons};
const struct WildPokemonInfo gPeradonForestNorth_WaterMonsInfo = {1, gPeradonForestNorth_WaterMons};
const struct WildPokemonInfo gPeradonForestNorth_FishingMonsInfo = {20, gPeradonForestNorth_FishingMons};
const struct WildPokemonInfo gPeradonForestSouth_LandMonsInfo = {5, gPeradonForestSouth_LandMons};
const struct WildPokemonInfo gPeradonForestSouth_WaterMonsInfo = {1, gPeradonForestSouth_WaterMons};
const struct WildPokemonInfo gPeradonForestSouth_FishingMonsInfo = {20, gPeradonForestSouth_FishingMons};
const struct WildPokemonInfo gOrichelleGarden_LandMonsInfo = {52, gOrichelleGarden_LandMons};
const struct WildPokemonInfo gSeppireCoveOverworld_WaterMonsInfo = {2, gSeppireCoveOverworld_WaterMons};
const struct WildPokemonInfo gSeppireCoveOverworld_FishingMonsInfo = {20, gSeppireCoveOverworld_FishingMons};
const struct WildPokemonInfo gSeppireCove1f_LandMonsInfo = {5, gSeppireCove1f_LandMons};
const struct WildPokemonInfo gSeppireCoveB2f_LandMonsInfo = {5, gSeppireCoveB2f_LandMons};
const struct WildPokemonInfo gSeppireCoveB2f_WaterMonsInfo = {13, gSeppireCoveB2f_WaterMons};
const struct WildPokemonInfo gSeppireCoveB2f_RockMonsInfo = {50, gSeppireCoveB2f_RockMons};
const struct WildPokemonInfo gSeppireCoveB2f_FishingMonsInfo = {20, gSeppireCoveB2f_FishingMons};
const struct WildPokemonInfo gSeppireCoveB1f_LandMonsInfo = {5, gSeppireCoveB1f_LandMons};
const struct WildPokemonInfo gSeppireCoveB1f_RockMonsInfo = {50, gSeppireCoveB1f_RockMons};
const struct WildPokemonInfo gMimmettJungleCenter_LandMonsInfo = {14, gMimmettJungleCenter_LandMons};
const struct WildPokemonInfo gMimmettJungleSouth_LandMonsInfo = {14, gMimmettJungleSouth_LandMons};
const struct WildPokemonInfo gMimmettJungleEast_LandMonsInfo = {14, gMimmettJungleEast_LandMons};
const struct WildPokemonInfo gSeppireCoveSideRoom_LandMonsInfo = {5, gSeppireCoveSideRoom_LandMons};
const struct WildPokemonInfo gSeppireCoveSideRoom_WaterMonsInfo = {13, gSeppireCoveSideRoom_WaterMons};
const struct WildPokemonInfo gSeppireCoveSideRoom_FishingMonsInfo = {20, gSeppireCoveSideRoom_FishingMons};
const struct WildPokemonInfo gMimmettJungleNorth_LandMonsInfo = {14, gMimmettJungleNorth_LandMons};
const struct WildPokemonInfo gHessonPass1f_LandMonsInfo = {3, gHessonPass1f_LandMons};
const struct WildPokemonInfo gHessonPass1f_RockMonsInfo = {50, gHessonPass1f_RockMons};
const struct WildPokemonInfo gHessonPass2f_LandMonsInfo = {3, gHessonPass2f_LandMons};
const struct WildPokemonInfo gHessonPass2f_RockMonsInfo = {50, gHessonPass2f_RockMons};
const struct WildPokemonInfo gHessonPassB1f_LandMonsInfo = {3, gHessonPassB1f_LandMons};
const struct WildPokemonInfo gHessonPassB1f_RockMonsInfo = {50, gHessonPassB1f_RockMons};
const struct WildPokemonInfo gCalicinBay_LandMonsInfo = {21, gCalicinBay_LandMons};
const struct WildPokemonInfo gCalicinBay_WaterMonsInfo = {1, gCalicinBay_WaterMons};
const struct WildPokemonInfo gCalicinBay_FishingMonsInfo = {20, gCalicinBay_FishingMons};
const struct WildPokemonInfo gUteyanRuinsOverworld_LandMonsInfo = {21, gUteyanRuinsOverworld_LandMons};
const struct WildPokemonInfo gUteyanRuinsOverworld_RockMonsInfo = {50, gUteyanRuinsOverworld_RockMons};
const struct WildPokemonInfo gUteyanRuinsCave1f_LandMonsInfo = {7, gUteyanRuinsCave1f_LandMons};
const struct WildPokemonInfo gUteyanRuinsCave1f_WaterMonsInfo = {13, gUteyanRuinsCave1f_WaterMons};
const struct WildPokemonInfo gUteyanRuinsCave1f_RockMonsInfo = {50, gUteyanRuinsCave1f_RockMons};
const struct WildPokemonInfo gUteyanRuinsCave1f_FishingMonsInfo = {20, gUteyanRuinsCave1f_FishingMons};
const struct WildPokemonInfo gUteyanRuinsCave2f_LandMonsInfo = {7, gUteyanRuinsCave2f_LandMons};
const struct WildPokemonInfo gUteyanRuinsCave2f_WaterMonsInfo = {13, gUteyanRuinsCave2f_WaterMons};
const struct WildPokemonInfo gUteyanRuinsCave2f_RockMonsInfo = {50, gUteyanRuinsCave2f_RockMons};
const struct WildPokemonInfo gUteyanRuinsCave2f_FishingMonsInfo = {20, gUteyanRuinsCave2f_FishingMons};
const struct WildPokemonInfo gCarnelidgeVolcanoExterior_LandMonsInfo = {21, gCarnelidgeVolcanoExterior_LandMons};
const struct WildPokemonInfo gCarnelidgeVolcanoExterior_RockMonsInfo = {50, gCarnelidgeVolcanoExterior_RockMons};
const struct WildPokemonInfo gCarnelidgeVolcanoF1_LandMonsInfo = {3, gCarnelidgeVolcanoF1_LandMons};
const struct WildPokemonInfo gCarnelidgeVolcanoF1_WaterMonsInfo = {13, gCarnelidgeVolcanoF1_WaterMons};
const struct WildPokemonInfo gCarnelidgeVolcanoF1_RockMonsInfo = {50, gCarnelidgeVolcanoF1_RockMons};
const struct WildPokemonInfo gCarnelidgeVolcanoVolcanionRoom_LandMonsInfo = {3, gCarnelidgeVolcanoVolcanionRoom_LandMons};
const struct WildPokemonInfo gCarnelidgeVolcanoVolcanionRoom_RockMonsInfo = {50, gCarnelidgeVolcanoVolcanionRoom_RockMons};
const struct WildPokemonInfo gCarnelidgeVolcanoF2_LandMonsInfo = {3, gCarnelidgeVolcanoF2_LandMons};
const struct WildPokemonInfo gCarnelidgeVolcanoF2_WaterMonsInfo = {13, gCarnelidgeVolcanoF2_WaterMons};
const struct WildPokemonInfo gCarnelidgeVolcanoF3_LandMonsInfo = {3, gCarnelidgeVolcanoF3_LandMons};
const struct WildPokemonInfo gTormaCaveB2f_LandMonsInfo = {5, gTormaCaveB2f_LandMons};
const struct WildPokemonInfo gTormaCaveB2f_RockMonsInfo = {50, gTormaCaveB2f_RockMons};
const struct WildPokemonInfo gCarnelidgeVolcanoBf1_LandMonsInfo = {3, gCarnelidgeVolcanoBf1_LandMons};
const struct WildPokemonInfo gCarnelidgeVolcanoBf1_WaterMonsInfo = {13, gCarnelidgeVolcanoBf1_WaterMons};
const struct WildPokemonInfo gCarnelidgeVolcanoBf1_RockMonsInfo = {50, gCarnelidgeVolcanoBf1_RockMons};
const struct WildPokemonInfo gVictoryRoad3f_LandMonsInfo = {3, gVictoryRoad3f_LandMons};
const struct WildPokemonInfo gVictoryRoadOutside_LandMonsInfo = {21, gVictoryRoadOutside_LandMons};
const struct WildPokemonInfo gVictoryRoadOutside_WaterMonsInfo = {13, gVictoryRoadOutside_WaterMons};
const struct WildPokemonInfo gVictoryRoadOutside_FishingMonsInfo = {20, gVictoryRoadOutside_FishingMons};
const struct WildPokemonInfo gVictoryRoadBackRoom_LandMonsInfo = {5, gVictoryRoadBackRoom_LandMons};
const struct WildPokemonInfo gRoute20_LandMonsInfo = {21, gRoute20_LandMons};
const struct WildPokemonInfo gRoute20Cave_LandMonsInfo = {7, gRoute20Cave_LandMons};
const struct WildPokemonInfo gRoute20Cave_RockMonsInfo = {50, gRoute20Cave_RockMons};
const struct WildPokemonInfo gRoute23Cave_LandMonsInfo = {21, gRoute23Cave_LandMons};
const struct WildPokemonInfo gRoute23Cave_WaterMonsInfo = {13, gRoute23Cave_WaterMons};
const struct WildPokemonInfo gRoute23Cave_FishingMonsInfo = {20, gRoute23Cave_FishingMons};
const struct WildPokemonInfo gRoute12ScaldingSpaBackRoom_LandMonsInfo = {3, gRoute12ScaldingSpaBackRoom_LandMons};
const struct WildPokemonInfo gRoute12ScaldingSpaBackRoom_RockMonsInfo = {150, gRoute12ScaldingSpaBackRoom_RockMons};
const struct WildPokemonInfo gRoute12ScaldingSpaGlastrierHall_LandMonsInfo = {3, gRoute12ScaldingSpaGlastrierHall_LandMons};
const struct WildPokemonInfo gRoute12ScaldingSpaGlastrierHall_RockMonsInfo = {150, gRoute12ScaldingSpaGlastrierHall_RockMons};
const struct WildPokemonInfo gVictoryRoad1f_LandMonsInfo = {3, gVictoryRoad1f_LandMons};
const struct WildPokemonInfo gVictoryRoad1f_WaterMonsInfo = {13, gVictoryRoad1f_WaterMons};
const struct WildPokemonInfo gVictoryRoad1f_FishingMonsInfo = {20, gVictoryRoad1f_FishingMons};
const struct WildPokemonInfo gVictoryRoad2f_LandMonsInfo = {3, gVictoryRoad2f_LandMons};
const struct WildPokemonInfo gRoute12West_LandMonsInfo = {21, gRoute12West_LandMons};
const struct WildPokemonInfo gRoute12West_WaterMonsInfo = {13, gRoute12West_WaterMons};
const struct WildPokemonInfo gRoute12West_RockMonsInfo = {50, gRoute12West_RockMons};
const struct WildPokemonInfo gRoute12West_FishingMonsInfo = {20, gRoute12West_FishingMons};
const struct WildPokemonInfo gProfessorsConservatoryGrassArea_LandMonsInfo = {21, gProfessorsConservatoryGrassArea_LandMons};
const struct WildPokemonInfo gProfessorsConservatoryFireArea_LandMonsInfo = {21, gProfessorsConservatoryFireArea_LandMons};
const struct WildPokemonInfo gProfessorsConservatoryWaterArea_LandMonsInfo = {21, gProfessorsConservatoryWaterArea_LandMons};
const struct WildPokemonInfo gRoute11North_LandMonsInfo = {21, gRoute11North_LandMons};
const struct WildPokemonInfo gRoute1_LandMonsInfo = {21, gRoute1_LandMons};
const struct WildPokemonInfo gRoute1_WaterMonsInfo = {1, gRoute1_WaterMons};
const struct WildPokemonInfo gRoute1_FishingMonsInfo = {20, gRoute1_FishingMons};
const struct WildPokemonInfo gRoute2_LandMonsInfo = {21, gRoute2_LandMons};
const struct WildPokemonInfo gRoute2_WaterMonsInfo = {13, gRoute2_WaterMons};
const struct WildPokemonInfo gRoute2_FishingMonsInfo = {20, gRoute2_FishingMons};
const struct WildPokemonInfo gRoute3_LandMonsInfo = {21, gRoute3_LandMons};
const struct WildPokemonInfo gRoute3_RockMonsInfo = {50, gRoute3_RockMons};
const struct WildPokemonInfo gRoute4_LandMonsInfo = {21, gRoute4_LandMons};
const struct WildPokemonInfo gRoute4_RockMonsInfo = {50, gRoute4_RockMons};
const struct WildPokemonInfo gRoute5_LandMonsInfo = {21, gRoute5_LandMons};
const struct WildPokemonInfo gRoute6_LandMonsInfo = {21, gRoute6_LandMons};
const struct WildPokemonInfo gRoute6_WaterMonsInfo = {1, gRoute6_WaterMons};
const struct WildPokemonInfo gRoute6_RockMonsInfo = {50, gRoute6_RockMons};
const struct WildPokemonInfo gRoute6_FishingMonsInfo = {20, gRoute6_FishingMons};
const struct WildPokemonInfo gRoute7_LandMonsInfo = {21, gRoute7_LandMons};
const struct WildPokemonInfo gRoute8_LandMonsInfo = {21, gRoute8_LandMons};
const struct WildPokemonInfo gRoute8_WaterMonsInfo = {1, gRoute8_WaterMons};
const struct WildPokemonInfo gRoute8_RockMonsInfo = {50, gRoute8_RockMons};
const struct WildPokemonInfo gRoute8_FishingMonsInfo = {20, gRoute8_FishingMons};
const struct WildPokemonInfo gRoute9_LandMonsInfo = {21, gRoute9_LandMons};
const struct WildPokemonInfo gRoute10_LandMonsInfo = {21, gRoute10_LandMons};
const struct WildPokemonInfo gRoute10_WaterMonsInfo = {2, gRoute10_WaterMons};
const struct WildPokemonInfo gRoute10_FishingMonsInfo = {20, gRoute10_FishingMons};
const struct WildPokemonInfo gRoute11South_LandMonsInfo = {21, gRoute11South_LandMons};
const struct WildPokemonInfo gRoute11South_RockMonsInfo = {50, gRoute11South_RockMons};
const struct WildPokemonInfo gRoute12East_LandMonsInfo = {21, gRoute12East_LandMons};
const struct WildPokemonInfo gRoute12East_RockMonsInfo = {50, gRoute12East_RockMons};
const struct WildPokemonInfo gRoute13_LandMonsInfo = {5, gRoute13_LandMons};
const struct WildPokemonInfo gRoute13_WaterMonsInfo = {1, gRoute13_WaterMons};
const struct WildPokemonInfo gRoute13_RockMonsInfo = {50, gRoute13_RockMons};
const struct WildPokemonInfo gRoute13_FishingMonsInfo = {20, gRoute13_FishingMons};
const struct WildPokemonInfo gRoute14_LandMonsInfo = {21, gRoute14_LandMons};
const struct WildPokemonInfo gRoute14_WaterMonsInfo = {2, gRoute14_WaterMons};
const struct WildPokemonInfo gRoute14_FishingMonsInfo = {20, gRoute14_FishingMons};
const struct WildPokemonInfo gRoute15North_LandMonsInfo = {21, gRoute15North_LandMons};
const struct WildPokemonInfo gRoute15North_WaterMonsInfo = {2, gRoute15North_WaterMons};
const struct WildPokemonInfo gRoute15North_FishingMonsInfo = {20, gRoute15North_FishingMons};
const struct WildPokemonInfo gRoute16_LandMonsInfo = {21, gRoute16_LandMons};
const struct WildPokemonInfo gRoute16_WaterMonsInfo = {2, gRoute16_WaterMons};
const struct WildPokemonInfo gRoute16_FishingMonsInfo = {20, gRoute16_FishingMons};
const struct WildPokemonInfo gRoute17_LandMonsInfo = {21, gRoute17_LandMons};
const struct WildPokemonInfo gRoute17_WaterMonsInfo = {13, gRoute17_WaterMons};
const struct WildPokemonInfo gRoute17_FishingMonsInfo = {20, gRoute17_FishingMons};
const struct WildPokemonInfo gRoute18_LandMonsInfo = {21, gRoute18_LandMons};
const struct WildPokemonInfo gRoute18_WaterMonsInfo = {13, gRoute18_WaterMons};
const struct WildPokemonInfo gRoute18_FishingMonsInfo = {20, gRoute18_FishingMons};
const struct WildPokemonInfo gRoute19_LandMonsInfo = {21, gRoute19_LandMons};
const struct WildPokemonInfo gRoute19_WaterMonsInfo = {13, gRoute19_WaterMons};
const struct WildPokemonInfo gRoute19_FishingMonsInfo = {20, gRoute19_FishingMons};
const struct WildPokemonInfo gRoute21_LandMonsInfo = {21, gRoute21_LandMons};
const struct WildPokemonInfo gRoute21_RockMonsInfo = {50, gRoute21_RockMons};
const struct WildPokemonInfo gSecretPath_LandMonsInfo = {21, gSecretPath_LandMons};
const struct WildPokemonInfo gSecretPath_RockMonsInfo = {50, gSecretPath_RockMons};
const struct WildPokemonInfo gRoute22_LandMonsInfo = {21, gRoute22_LandMons};
const struct WildPokemonInfo gRoute22_WaterMonsInfo = {13, gRoute22_WaterMons};
const struct WildPokemonInfo gRoute22_FishingMonsInfo = {20, gRoute22_FishingMons};
const struct WildPokemonInfo gRoute23_LandMonsInfo = {21, gRoute23_LandMons};
const struct WildPokemonInfo gRoute23_WaterMonsInfo = {2, gRoute23_WaterMons};
const struct WildPokemonInfo gRoute23_FishingMonsInfo = {20, gRoute23_FishingMons};
const struct WildPokemonInfo gRoute24_LandMonsInfo = {21, gRoute24_LandMons};
const struct WildPokemonInfo gRoute24_WaterMonsInfo = {2, gRoute24_WaterMons};
const struct WildPokemonInfo gRoute24_RockMonsInfo = {50, gRoute24_RockMons};
const struct WildPokemonInfo gRoute24_FishingMonsInfo = {20, gRoute24_FishingMons};
const struct WildPokemonInfo gDaimynCity_LandMonsInfo = {21, gDaimynCity_LandMons};
const struct WildPokemonInfo gHeleoCity_LandMonsInfo = {21, gHeleoCity_LandMons};
const struct WildPokemonInfo gLaplazTown_FishingMonsInfo = {20, gLaplazTown_FishingMons};
const struct WildPokemonInfo gRoute17Cave1fBackRoom_LandMonsInfo = {5, gRoute17Cave1fBackRoom_LandMons};
const struct WildPokemonInfo gRoute17CaveB1f_LandMonsInfo = {5, gRoute17CaveB1f_LandMons};
const struct WildPokemonInfo gRoute17CaveB1f_RockMonsInfo = {50, gRoute17CaveB1f_RockMons};
const struct WildPokemonInfo gDaimynFactoryInterior_LandMonsInfo = {5, gDaimynFactoryInterior_LandMons};
const struct WildPokemonInfo gUteyanRuinsChamber1_LandMonsInfo = {7, gUteyanRuinsChamber1_LandMons};
const struct WildPokemonInfo gUteyanRuinsChamber2_LandMonsInfo = {7, gUteyanRuinsChamber2_LandMons};
const struct WildPokemonInfo gUteyanRuinsChamber3_LandMonsInfo = {7, gUteyanRuinsChamber3_LandMons};
const struct WildPokemonInfo gUteyanRuinsChamber4_LandMonsInfo = {7, gUteyanRuinsChamber4_LandMons};
const struct WildPokemonInfo gUteyanRuinsChamber5_LandMonsInfo = {7, gUteyanRuinsChamber5_LandMons};
const struct WildPokemonInfo gRubarrDesertB2f_LandMonsInfo = {5, gRubarrDesertB2f_LandMons};
const struct WildPokemonInfo gRubarrDesertB2f_RockMonsInfo = {50, gRubarrDesertB2f_RockMons};
const struct WildPokemonInfo gRhodanziCity_WaterMonsInfo = {1, gRhodanziCity_WaterMons};
const struct WildPokemonInfo gRhodanziCity_FishingMonsInfo = {20, gRhodanziCity_FishingMons};
const struct WildPokemonInfo gRoute17Cave1f_LandMonsInfo = {5, gRoute17Cave1f_LandMons};
const struct WildPokemonInfo gRoute17Cave1f_WaterMonsInfo = {13, gRoute17Cave1f_WaterMons};
const struct WildPokemonInfo gRoute17Cave1f_RockMonsInfo = {50, gRoute17Cave1f_RockMons};
const struct WildPokemonInfo gRoute17Cave1f_FishingMonsInfo = {20, gRoute17Cave1f_FishingMons};
const struct WildPokemonInfo gHeleoRanchExterior_LandMonsInfo = {5, gHeleoRanchExterior_LandMons};
const struct WildPokemonInfo gHeleoRanchExterior_WaterMonsInfo = {13, gHeleoRanchExterior_WaterMons};
const struct WildPokemonInfo gHeleoRanchExterior_FishingMonsInfo = {20, gHeleoRanchExterior_FishingMons};
const struct WildPokemonInfo gForgottenManseTunnel_LandMonsInfo = {10, gForgottenManseTunnel_LandMons};
const struct WildPokemonInfo gForgottenManseTunnel_FishingMonsInfo = {20, gForgottenManseTunnel_FishingMons};
const struct WildPokemonInfo gForgottenManse1f_LandMonsInfo = {7, gForgottenManse1f_LandMons};
const struct WildPokemonInfo gForgottenManse2f_LandMonsInfo = {7, gForgottenManse2f_LandMons};
const struct WildPokemonInfo gForgottenManseBasement_LandMonsInfo = {7, gForgottenManseBasement_LandMons};
const struct WildPokemonInfo gForgottenManseExterior_LandMonsInfo = {21, gForgottenManseExterior_LandMons};
const struct WildPokemonInfo gDaimynCityFactory_LandMonsInfo = {21, gDaimynCityFactory_LandMons};
const struct WildPokemonInfo gDaimynCityFactory_RockMonsInfo = {50, gDaimynCityFactory_RockMons};
const struct WildPokemonInfo gRoute10Cave_LandMonsInfo = {5, gRoute10Cave_LandMons};
const struct WildPokemonInfo gRoute10Cave_RockMonsInfo = {50, gRoute10Cave_RockMons};
const struct WildPokemonInfo gRoute18Cave_LandMonsInfo = {10, gRoute18Cave_LandMons};
const struct WildPokemonInfo gRoute18Cave_RockMonsInfo = {50, gRoute18Cave_RockMons};
const struct WildPokemonInfo gRoute13Cave1f_LandMonsInfo = {3, gRoute13Cave1f_LandMons};
const struct WildPokemonInfo gRoute13Cave1f_WaterMonsInfo = {1, gRoute13Cave1f_WaterMons};
const struct WildPokemonInfo gRoute13Cave1f_FishingMonsInfo = {20, gRoute13Cave1f_FishingMons};
const struct WildPokemonInfo gRoute13CaveB1f_LandMonsInfo = {3, gRoute13CaveB1f_LandMons};
const struct WildPokemonInfo gRoute13CaveB1f_RockMonsInfo = {50, gRoute13CaveB1f_RockMons};
const struct WildPokemonInfo gRoute13CaveB2f_LandMonsInfo = {3, gRoute13CaveB2f_LandMons};
const struct WildPokemonInfo gRoute13CaveB2f_RockMonsInfo = {50, gRoute13CaveB2f_RockMons};
const struct WildPokemonInfo gRoute15South_LandMonsInfo = {21, gRoute15South_LandMons};
const struct WildPokemonInfo gRoute15South_WaterMonsInfo = {2, gRoute15South_WaterMons};
const struct WildPokemonInfo gRoute15South_FishingMonsInfo = {20, gRoute15South_FishingMons};
const struct WildPokemonInfo gUltraGlade_LandMonsInfo = {21, gUltraGlade_LandMons};
const struct WildPokemonInfo gUltraCrevice_LandMonsInfo = {50, gUltraCrevice_LandMons};
const struct WildPokemonInfo gUltraCrevice_WaterMonsInfo = {13, gUltraCrevice_WaterMons};
const struct WildPokemonInfo gUltraCrevice_FishingMonsInfo = {20, gUltraCrevice_FishingMons};
const struct WildPokemonInfo gUltraArchipelago_WaterMonsInfo = {13, gUltraArchipelago_WaterMons};
const struct WildPokemonInfo gUltraArchipelago_FishingMonsInfo = {20, gUltraArchipelago_FishingMons};
const struct WildPokemonInfo gUltraCity_LandMonsInfo = {21, gUltraCity_LandMons};
const struct WildPokemonInfo gUltraMeadow_LandMonsInfo = {21, gUltraMeadow_LandMons};
const struct WildPokemonInfo gUltraMarsh_LandMonsInfo = {21, gUltraMarsh_LandMons};
const struct WildPokemonInfo gUltraMarsh_WaterMonsInfo = {13, gUltraMarsh_WaterMons};
const struct WildPokemonInfo gUltraMarsh_FishingMonsInfo = {20, gUltraMarsh_FishingMons};
const struct WildPokemonInfo gUltraBadlands_LandMonsInfo = {21, gUltraBadlands_LandMons};

// Daytime/default table; also the fallback for the time-of-day tables above.
// Only maps listed here have wild Pokemon (the base ROM table at 0x83AFD00 is no longer read).
const struct WildPokemonHeader gWildMonHeaders[] =
{
	{
		.mapGroup = MAP_GROUP(VARISI_FOREST),
		.mapNum = MAP_NUM(VARISI_FOREST),
		.landMonsInfo = &gVarisiForest_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(RUBARR_DESERT),
		.mapNum = MAP_NUM(RUBARR_DESERT),
		.landMonsInfo = &gRubarrDesert_LandMonsInfo,
		.waterMonsInfo = &gRubarrDesert_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRubarrDesert_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(RUBARR_DESERT_B1F),
		.mapNum = MAP_NUM(RUBARR_DESERT_B1F),
		.landMonsInfo = &gRubarrDesertB1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRubarrDesertB1f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(RUBARR_DESERT_CONNECTING_ROOMS),
		.mapNum = MAP_NUM(RUBARR_DESERT_CONNECTING_ROOMS),
		.landMonsInfo = &gRubarrDesertConnectingRooms_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRubarrDesertConnectingRooms_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(TORMA_CAVE_B1F),
		.mapNum = MAP_NUM(TORMA_CAVE_B1F),
		.landMonsInfo = &gTormaCaveB1f_LandMonsInfo,
		.waterMonsInfo = &gTormaCaveB1f_WaterMonsInfo,
		.rockSmashMonsInfo = &gTormaCaveB1f_RockMonsInfo,
		.fishingMonsInfo = &gTormaCaveB1f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(LAKE_LAPLAZ),
		.mapNum = MAP_NUM(LAKE_LAPLAZ),
		.landMonsInfo = &gLakeLaplaz_LandMonsInfo,
		.waterMonsInfo = &gLakeLaplaz_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gLakeLaplaz_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(PERADON_FOREST_NORTH),
		.mapNum = MAP_NUM(PERADON_FOREST_NORTH),
		.landMonsInfo = &gPeradonForestNorth_LandMonsInfo,
		.waterMonsInfo = &gPeradonForestNorth_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gPeradonForestNorth_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(PERADON_FOREST_SOUTH),
		.mapNum = MAP_NUM(PERADON_FOREST_SOUTH),
		.landMonsInfo = &gPeradonForestSouth_LandMonsInfo,
		.waterMonsInfo = &gPeradonForestSouth_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gPeradonForestSouth_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ORICHELLE_GARDEN),
		.mapNum = MAP_NUM(ORICHELLE_GARDEN),
		.landMonsInfo = &gOrichelleGarden_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(SEPPIRE_COVE_OVERWORLD),
		.mapNum = MAP_NUM(SEPPIRE_COVE_OVERWORLD),
		.landMonsInfo = NULL,
		.waterMonsInfo = &gSeppireCoveOverworld_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gSeppireCoveOverworld_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(SEPPIRE_COVE_1F),
		.mapNum = MAP_NUM(SEPPIRE_COVE_1F),
		.landMonsInfo = &gSeppireCove1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(SEPPIRE_COVE_B2F),
		.mapNum = MAP_NUM(SEPPIRE_COVE_B2F),
		.landMonsInfo = &gSeppireCoveB2f_LandMonsInfo,
		.waterMonsInfo = &gSeppireCoveB2f_WaterMonsInfo,
		.rockSmashMonsInfo = &gSeppireCoveB2f_RockMonsInfo,
		.fishingMonsInfo = &gSeppireCoveB2f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(SEPPIRE_COVE_B1F),
		.mapNum = MAP_NUM(SEPPIRE_COVE_B1F),
		.landMonsInfo = &gSeppireCoveB1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gSeppireCoveB1f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(MIMMETT_JUNGLE_CENTER),
		.mapNum = MAP_NUM(MIMMETT_JUNGLE_CENTER),
		.landMonsInfo = &gMimmettJungleCenter_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(MIMMETT_JUNGLE_SOUTH),
		.mapNum = MAP_NUM(MIMMETT_JUNGLE_SOUTH),
		.landMonsInfo = &gMimmettJungleSouth_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(MIMMETT_JUNGLE_EAST),
		.mapNum = MAP_NUM(MIMMETT_JUNGLE_EAST),
		.landMonsInfo = &gMimmettJungleEast_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(SEPPIRE_COVE_SIDE_ROOM),
		.mapNum = MAP_NUM(SEPPIRE_COVE_SIDE_ROOM),
		.landMonsInfo = &gSeppireCoveSideRoom_LandMonsInfo,
		.waterMonsInfo = &gSeppireCoveSideRoom_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gSeppireCoveSideRoom_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(MIMMETT_JUNGLE_NORTH),
		.mapNum = MAP_NUM(MIMMETT_JUNGLE_NORTH),
		.landMonsInfo = &gMimmettJungleNorth_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(HESSON_PASS_1F),
		.mapNum = MAP_NUM(HESSON_PASS_1F),
		.landMonsInfo = &gHessonPass1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gHessonPass1f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(HESSON_PASS_2F),
		.mapNum = MAP_NUM(HESSON_PASS_2F),
		.landMonsInfo = &gHessonPass2f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gHessonPass2f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(HESSON_PASS_B1F),
		.mapNum = MAP_NUM(HESSON_PASS_B1F),
		.landMonsInfo = &gHessonPassB1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gHessonPassB1f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CALICIN_BAY),
		.mapNum = MAP_NUM(CALICIN_BAY),
		.landMonsInfo = &gCalicinBay_LandMonsInfo,
		.waterMonsInfo = &gCalicinBay_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gCalicinBay_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_OVERWORLD),
		.mapNum = MAP_NUM(UTEYAN_RUINS_OVERWORLD),
		.landMonsInfo = &gUteyanRuinsOverworld_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gUteyanRuinsOverworld_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CAVE_1F),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CAVE_1F),
		.landMonsInfo = &gUteyanRuinsCave1f_LandMonsInfo,
		.waterMonsInfo = &gUteyanRuinsCave1f_WaterMonsInfo,
		.rockSmashMonsInfo = &gUteyanRuinsCave1f_RockMonsInfo,
		.fishingMonsInfo = &gUteyanRuinsCave1f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CAVE_2F),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CAVE_2F),
		.landMonsInfo = &gUteyanRuinsCave2f_LandMonsInfo,
		.waterMonsInfo = &gUteyanRuinsCave2f_WaterMonsInfo,
		.rockSmashMonsInfo = &gUteyanRuinsCave2f_RockMonsInfo,
		.fishingMonsInfo = &gUteyanRuinsCave2f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(CARNELIDGE_VOLCANO_EXTERIOR),
		.mapNum = MAP_NUM(CARNELIDGE_VOLCANO_EXTERIOR),
		.landMonsInfo = &gCarnelidgeVolcanoExterior_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gCarnelidgeVolcanoExterior_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CARNELIDGE_VOLCANO_F1),
		.mapNum = MAP_NUM(CARNELIDGE_VOLCANO_F1),
		.landMonsInfo = &gCarnelidgeVolcanoF1_LandMonsInfo,
		.waterMonsInfo = &gCarnelidgeVolcanoF1_WaterMonsInfo,
		.rockSmashMonsInfo = &gCarnelidgeVolcanoF1_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CARNELIDGE_VOLCANO_VOLCANION_ROOM),
		.mapNum = MAP_NUM(CARNELIDGE_VOLCANO_VOLCANION_ROOM),
		.landMonsInfo = &gCarnelidgeVolcanoVolcanionRoom_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gCarnelidgeVolcanoVolcanionRoom_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CARNELIDGE_VOLCANO_F2),
		.mapNum = MAP_NUM(CARNELIDGE_VOLCANO_F2),
		.landMonsInfo = &gCarnelidgeVolcanoF2_LandMonsInfo,
		.waterMonsInfo = &gCarnelidgeVolcanoF2_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CARNELIDGE_VOLCANO_F3),
		.mapNum = MAP_NUM(CARNELIDGE_VOLCANO_F3),
		.landMonsInfo = &gCarnelidgeVolcanoF3_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(TORMA_CAVE_B2F),
		.mapNum = MAP_NUM(TORMA_CAVE_B2F),
		.landMonsInfo = &gTormaCaveB2f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gTormaCaveB2f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(CARNELIDGE_VOLCANO_BF1),
		.mapNum = MAP_NUM(CARNELIDGE_VOLCANO_BF1),
		.landMonsInfo = &gCarnelidgeVolcanoBf1_LandMonsInfo,
		.waterMonsInfo = &gCarnelidgeVolcanoBf1_WaterMonsInfo,
		.rockSmashMonsInfo = &gCarnelidgeVolcanoBf1_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_3F),
		.mapNum = MAP_NUM(VICTORY_ROAD_3F),
		.landMonsInfo = &gVictoryRoad3f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_OUTSIDE),
		.mapNum = MAP_NUM(VICTORY_ROAD_OUTSIDE),
		.landMonsInfo = &gVictoryRoadOutside_LandMonsInfo,
		.waterMonsInfo = &gVictoryRoadOutside_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gVictoryRoadOutside_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_BACK_ROOM),
		.mapNum = MAP_NUM(VICTORY_ROAD_BACK_ROOM),
		.landMonsInfo = &gVictoryRoadBackRoom_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_20),
		.mapNum = MAP_NUM(ROUTE_20),
		.landMonsInfo = &gRoute20_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_20_CAVE),
		.mapNum = MAP_NUM(ROUTE_20_CAVE),
		.landMonsInfo = &gRoute20Cave_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute20Cave_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_23_CAVE),
		.mapNum = MAP_NUM(ROUTE_23_CAVE),
		.landMonsInfo = &gRoute23Cave_LandMonsInfo,
		.waterMonsInfo = &gRoute23Cave_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute23Cave_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE12_SCALDING_SPA_BACK_ROOM),
		.mapNum = MAP_NUM(ROUTE12_SCALDING_SPA_BACK_ROOM),
		.landMonsInfo = &gRoute12ScaldingSpaBackRoom_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute12ScaldingSpaBackRoom_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE12_SCALDING_SPA_GLASTRIER_HALL),
		.mapNum = MAP_NUM(ROUTE12_SCALDING_SPA_GLASTRIER_HALL),
		.landMonsInfo = &gRoute12ScaldingSpaGlastrierHall_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute12ScaldingSpaGlastrierHall_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_1F),
		.mapNum = MAP_NUM(VICTORY_ROAD_1F),
		.landMonsInfo = &gVictoryRoad1f_LandMonsInfo,
		.waterMonsInfo = &gVictoryRoad1f_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gVictoryRoad1f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(VICTORY_ROAD_2F),
		.mapNum = MAP_NUM(VICTORY_ROAD_2F),
		.landMonsInfo = &gVictoryRoad2f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_12_WEST),
		.mapNum = MAP_NUM(ROUTE_12_WEST),
		.landMonsInfo = &gRoute12West_LandMonsInfo,
		.waterMonsInfo = &gRoute12West_WaterMonsInfo,
		.rockSmashMonsInfo = &gRoute12West_RockMonsInfo,
		.fishingMonsInfo = &gRoute12West_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_GRASS_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_GRASS_AREA),
		.landMonsInfo = &gProfessorsConservatoryGrassArea_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_FIRE_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_FIRE_AREA),
		.landMonsInfo = &gProfessorsConservatoryFireArea_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(PROFESSORS_CONSERVATORY_WATER_AREA),
		.mapNum = MAP_NUM(PROFESSORS_CONSERVATORY_WATER_AREA),
		.landMonsInfo = &gProfessorsConservatoryWaterArea_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_11_NORTH),
		.mapNum = MAP_NUM(ROUTE_11_NORTH),
		.landMonsInfo = &gRoute11North_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_1),
		.mapNum = MAP_NUM(ROUTE_1),
		.landMonsInfo = &gRoute1_LandMonsInfo,
		.waterMonsInfo = &gRoute1_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute1_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_2),
		.mapNum = MAP_NUM(ROUTE_2),
		.landMonsInfo = &gRoute2_LandMonsInfo,
		.waterMonsInfo = &gRoute2_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute2_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_3),
		.mapNum = MAP_NUM(ROUTE_3),
		.landMonsInfo = &gRoute3_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute3_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_4),
		.mapNum = MAP_NUM(ROUTE_4),
		.landMonsInfo = &gRoute4_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute4_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_5),
		.mapNum = MAP_NUM(ROUTE_5),
		.landMonsInfo = &gRoute5_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_6),
		.mapNum = MAP_NUM(ROUTE_6),
		.landMonsInfo = &gRoute6_LandMonsInfo,
		.waterMonsInfo = &gRoute6_WaterMonsInfo,
		.rockSmashMonsInfo = &gRoute6_RockMonsInfo,
		.fishingMonsInfo = &gRoute6_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_7),
		.mapNum = MAP_NUM(ROUTE_7),
		.landMonsInfo = &gRoute7_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_8),
		.mapNum = MAP_NUM(ROUTE_8),
		.landMonsInfo = &gRoute8_LandMonsInfo,
		.waterMonsInfo = &gRoute8_WaterMonsInfo,
		.rockSmashMonsInfo = &gRoute8_RockMonsInfo,
		.fishingMonsInfo = &gRoute8_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_9),
		.mapNum = MAP_NUM(ROUTE_9),
		.landMonsInfo = &gRoute9_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_10),
		.mapNum = MAP_NUM(ROUTE_10),
		.landMonsInfo = &gRoute10_LandMonsInfo,
		.waterMonsInfo = &gRoute10_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute10_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_11_SOUTH),
		.mapNum = MAP_NUM(ROUTE_11_SOUTH),
		.landMonsInfo = &gRoute11South_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute11South_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_12_EAST),
		.mapNum = MAP_NUM(ROUTE_12_EAST),
		.landMonsInfo = &gRoute12East_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute12East_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_13),
		.mapNum = MAP_NUM(ROUTE_13),
		.landMonsInfo = &gRoute13_LandMonsInfo,
		.waterMonsInfo = &gRoute13_WaterMonsInfo,
		.rockSmashMonsInfo = &gRoute13_RockMonsInfo,
		.fishingMonsInfo = &gRoute13_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_14),
		.mapNum = MAP_NUM(ROUTE_14),
		.landMonsInfo = &gRoute14_LandMonsInfo,
		.waterMonsInfo = &gRoute14_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute14_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_15_NORTH),
		.mapNum = MAP_NUM(ROUTE_15_NORTH),
		.landMonsInfo = &gRoute15North_LandMonsInfo,
		.waterMonsInfo = &gRoute15North_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute15North_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_16),
		.mapNum = MAP_NUM(ROUTE_16),
		.landMonsInfo = &gRoute16_LandMonsInfo,
		.waterMonsInfo = &gRoute16_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute16_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_17),
		.mapNum = MAP_NUM(ROUTE_17),
		.landMonsInfo = &gRoute17_LandMonsInfo,
		.waterMonsInfo = &gRoute17_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute17_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_18),
		.mapNum = MAP_NUM(ROUTE_18),
		.landMonsInfo = &gRoute18_LandMonsInfo,
		.waterMonsInfo = &gRoute18_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute18_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_19),
		.mapNum = MAP_NUM(ROUTE_19),
		.landMonsInfo = &gRoute19_LandMonsInfo,
		.waterMonsInfo = &gRoute19_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute19_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_21),
		.mapNum = MAP_NUM(ROUTE_21),
		.landMonsInfo = &gRoute21_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute21_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(SECRET_PATH),
		.mapNum = MAP_NUM(SECRET_PATH),
		.landMonsInfo = &gSecretPath_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gSecretPath_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_22),
		.mapNum = MAP_NUM(ROUTE_22),
		.landMonsInfo = &gRoute22_LandMonsInfo,
		.waterMonsInfo = &gRoute22_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute22_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_23),
		.mapNum = MAP_NUM(ROUTE_23),
		.landMonsInfo = &gRoute23_LandMonsInfo,
		.waterMonsInfo = &gRoute23_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute23_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_24),
		.mapNum = MAP_NUM(ROUTE_24),
		.landMonsInfo = &gRoute24_LandMonsInfo,
		.waterMonsInfo = &gRoute24_WaterMonsInfo,
		.rockSmashMonsInfo = &gRoute24_RockMonsInfo,
		.fishingMonsInfo = &gRoute24_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(DAIMYN_CITY),
		.mapNum = MAP_NUM(DAIMYN_CITY),
		.landMonsInfo = &gDaimynCity_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(HELEO_CITY),
		.mapNum = MAP_NUM(HELEO_CITY),
		.landMonsInfo = &gHeleoCity_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(LAPLAZ_TOWN),
		.mapNum = MAP_NUM(LAPLAZ_TOWN),
		.landMonsInfo = NULL,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gLaplazTown_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE17_CAVE_1F_BACK_ROOM),
		.mapNum = MAP_NUM(ROUTE17_CAVE_1F_BACK_ROOM),
		.landMonsInfo = &gRoute17Cave1fBackRoom_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE17_CAVE_B1F),
		.mapNum = MAP_NUM(ROUTE17_CAVE_B1F),
		.landMonsInfo = &gRoute17CaveB1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute17CaveB1f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(DAIMYN_FACTORY_INTERIOR),
		.mapNum = MAP_NUM(DAIMYN_FACTORY_INTERIOR),
		.landMonsInfo = &gDaimynFactoryInterior_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CHAMBER_1),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CHAMBER_1),
		.landMonsInfo = &gUteyanRuinsChamber1_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CHAMBER_2),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CHAMBER_2),
		.landMonsInfo = &gUteyanRuinsChamber2_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CHAMBER_3),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CHAMBER_3),
		.landMonsInfo = &gUteyanRuinsChamber3_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CHAMBER_4),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CHAMBER_4),
		.landMonsInfo = &gUteyanRuinsChamber4_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(UTEYAN_RUINS_CHAMBER_5),
		.mapNum = MAP_NUM(UTEYAN_RUINS_CHAMBER_5),
		.landMonsInfo = &gUteyanRuinsChamber5_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(RUBARR_DESERT_B2F),
		.mapNum = MAP_NUM(RUBARR_DESERT_B2F),
		.landMonsInfo = &gRubarrDesertB2f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRubarrDesertB2f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(RHODANZI_CITY),
		.mapNum = MAP_NUM(RHODANZI_CITY),
		.landMonsInfo = NULL,
		.waterMonsInfo = &gRhodanziCity_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRhodanziCity_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE17_CAVE_1F),
		.mapNum = MAP_NUM(ROUTE17_CAVE_1F),
		.landMonsInfo = &gRoute17Cave1f_LandMonsInfo,
		.waterMonsInfo = &gRoute17Cave1f_WaterMonsInfo,
		.rockSmashMonsInfo = &gRoute17Cave1f_RockMonsInfo,
		.fishingMonsInfo = &gRoute17Cave1f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(HELEO_RANCH_EXTERIOR),
		.mapNum = MAP_NUM(HELEO_RANCH_EXTERIOR),
		.landMonsInfo = &gHeleoRanchExterior_LandMonsInfo,
		.waterMonsInfo = &gHeleoRanchExterior_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gHeleoRanchExterior_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_TUNNEL),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_TUNNEL),
		.landMonsInfo = &gForgottenManseTunnel_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gForgottenManseTunnel_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_1F),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_1F),
		.landMonsInfo = &gForgottenManse1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_2F),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_2F),
		.landMonsInfo = &gForgottenManse2f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_BASEMENT),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_BASEMENT),
		.landMonsInfo = &gForgottenManseBasement_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(FORGOTTEN_MANSE_EXTERIOR),
		.mapNum = MAP_NUM(FORGOTTEN_MANSE_EXTERIOR),
		.landMonsInfo = &gForgottenManseExterior_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(DAIMYN_CITY_FACTORY),
		.mapNum = MAP_NUM(DAIMYN_CITY_FACTORY),
		.landMonsInfo = &gDaimynCityFactory_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gDaimynCityFactory_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE10_CAVE),
		.mapNum = MAP_NUM(ROUTE10_CAVE),
		.landMonsInfo = &gRoute10Cave_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute10Cave_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE18_CAVE),
		.mapNum = MAP_NUM(ROUTE18_CAVE),
		.landMonsInfo = &gRoute18Cave_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute18Cave_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE13_CAVE_1F),
		.mapNum = MAP_NUM(ROUTE13_CAVE_1F),
		.landMonsInfo = &gRoute13Cave1f_LandMonsInfo,
		.waterMonsInfo = &gRoute13Cave1f_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute13Cave1f_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE13_CAVE_B1F),
		.mapNum = MAP_NUM(ROUTE13_CAVE_B1F),
		.landMonsInfo = &gRoute13CaveB1f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute13CaveB1f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE13_CAVE_B2F),
		.mapNum = MAP_NUM(ROUTE13_CAVE_B2F),
		.landMonsInfo = &gRoute13CaveB2f_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = &gRoute13CaveB2f_RockMonsInfo,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ROUTE_15_SOUTH),
		.mapNum = MAP_NUM(ROUTE_15_SOUTH),
		.landMonsInfo = &gRoute15South_LandMonsInfo,
		.waterMonsInfo = &gRoute15South_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gRoute15South_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_GLADE),
		.mapNum = MAP_NUM(ULTRA_SPACE_GLADE),
		.landMonsInfo = &gUltraGlade_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_CREVICE),
		.mapNum = MAP_NUM(ULTRA_SPACE_CREVICE),
		.landMonsInfo = &gUltraCrevice_LandMonsInfo,
		.waterMonsInfo = &gUltraCrevice_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gUltraCrevice_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_ARCHIPELAGO),
		.mapNum = MAP_NUM(ULTRA_SPACE_ARCHIPELAGO),
		.landMonsInfo = NULL,
		.waterMonsInfo = &gUltraArchipelago_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gUltraArchipelago_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_CITY),
		.mapNum = MAP_NUM(ULTRA_SPACE_CITY),
		.landMonsInfo = &gUltraCity_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_MEADOW),
		.mapNum = MAP_NUM(ULTRA_SPACE_MEADOW),
		.landMonsInfo = &gUltraMeadow_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_MARSH),
		.mapNum = MAP_NUM(ULTRA_SPACE_MARSH),
		.landMonsInfo = &gUltraMarsh_LandMonsInfo,
		.waterMonsInfo = &gUltraMarsh_WaterMonsInfo,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = &gUltraMarsh_FishingMonsInfo,
	},
	{
		.mapGroup = MAP_GROUP(ULTRA_SPACE_BADLANDS),
		.mapNum = MAP_NUM(ULTRA_SPACE_BADLANDS),
		.landMonsInfo = &gUltraBadlands_LandMonsInfo,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	},
	{
		.mapGroup = 0xFF,
		.mapNum = 0xFF,
		.landMonsInfo = NULL,
		.waterMonsInfo = NULL,
		.rockSmashMonsInfo = NULL,
		.fishingMonsInfo = NULL,
	}
};

const struct SwarmData gSwarmTable[] =
{
	{
		.mapName = MAPSEC_ROUTE_3,
		.species = SPECIES_RATTATA,
	},
	{
		.mapName = MAPSEC_ROUTE_14,
		.species = SPECIES_RAICHU_A,
	},
	{
		.mapName = MAPSEC_DAIMYN_CITY,
		.species = SPECIES_GRIMER,
	},
	{
		.mapName = MAPSEC_ROUTE_8,
		.species = SPECIES_SLOWPOKE_G,
	},
	{
		.mapName = MAPSEC_ROUTE_7,
		.species = SPECIES_FARFETCHD,
	},
	{
		.mapName = MAPSEC_VICTORY_ROAD,
		.species = SPECIES_WEEZING,
	},
	{
		.mapName = MAPSEC_ROUTE_9,
		.species = SPECIES_MR_MIME,
	},
	{
		.mapName = MAPSEC_ROUTE_16,
		.species = SPECIES_CORSOLA,
	},
	{
		.mapName = MAPSEC_TORMA_CAVE,
		.species = SPECIES_DARUMAKA,
	},
	{
		.mapName = MAPSEC_ROUTE_11_SOUTH,
		.species = SPECIES_STUNFISK,
	},
	{
		.mapName = MAPSEC_ROUTE_12_WEST,
		.species = SPECIES_SNEASEL_H,
	},
	{
		.mapName = MAPSEC_FORGOTTEN_MANSE,
		.species = SPECIES_ZORUA_H,
	},
	{
		.mapName = MAPSEC_ROUTE_8,
		.species = SPECIES_SLIGGOO_H,
	},
	{
		.mapName = MAPSEC_CALICIN_BAY,
		.species = SPECIES_AVALUGG_H,
	},
};

#ifdef SWARM_CHANGE_HOURLY
const u8 gSwarmOrders[31][24] =
{
	{2, 1, 14, 21, 5, 16, 3, 23, 7, 4, 18, 19, 13, 17, 6, 0, 8, 9, 20, 22, 10, 11, 15, 12},
	{16, 19, 13, 23, 7, 9, 21, 17, 22, 8, 4, 3, 6, 0, 11, 20, 12, 1, 10, 2, 15, 14, 18, 5},
	{17, 8, 16, 6, 12, 19, 18, 3, 14, 22, 13, 11, 23, 2, 7, 21, 20, 10, 5, 15, 9, 0, 1, 4},
	{13, 6, 15, 3, 14, 12, 0, 18, 10, 5, 2, 17, 16, 7, 9, 1, 4, 19, 11, 23, 21, 8, 20, 22},
	{12, 7, 18, 13, 10, 2, 5, 14, 11, 23, 20, 22, 8, 15, 17, 4, 19, 16, 0, 6, 21, 1, 9, 3},
	{8, 18, 12, 15, 20, 0, 1, 13, 5, 11, 14, 21, 17, 10, 4, 16, 22, 6, 2, 19, 23, 3, 7, 9},
	{13, 11, 7, 20, 22, 3, 14, 10, 18, 6, 5, 12, 15, 23, 19, 17, 21, 0, 9, 8, 2, 16, 4, 1},
	{11, 20, 4, 2, 16, 17, 13, 12, 0, 10, 15, 14, 1, 19, 5, 8, 9, 18, 7, 21, 3, 6, 22, 23},
	{22, 18, 11, 17, 2, 9, 20, 16, 0, 13, 1, 6, 3, 14, 15, 10, 5, 8, 23, 4, 12, 21, 19, 7},
	{2, 5, 11, 7, 3, 23, 19, 1, 9, 16, 13, 15, 21, 8, 20, 12, 18, 4, 14, 10, 6, 17, 22, 0},
	{10, 18, 5, 1, 13, 15, 22, 2, 4, 3, 17, 9, 19, 21, 0, 8, 16, 11, 12, 14, 7, 23, 6, 20},
	{6, 13, 0, 4, 22, 10, 23, 17, 8, 1, 5, 11, 2, 3, 12, 19, 15, 20, 18, 9, 14, 7, 21, 16},
	{0, 22, 17, 11, 8, 15, 9, 4, 2, 7, 21, 13, 12, 6, 14, 18, 10, 23, 1, 3, 5, 20, 16, 19},
	{15, 16, 20, 5, 4, 6, 2, 21, 3, 19, 7, 8, 14, 13, 10, 23, 11, 18, 22, 0, 17, 12, 1, 9},
	{7, 12, 2, 0, 18, 4, 16, 8, 20, 17, 22, 23, 9, 1, 5, 14, 6, 21, 15, 3, 13, 19, 10, 11},
	{21, 4, 8, 14, 15, 7, 17, 19, 6, 0, 9, 1, 20, 11, 2, 23, 12, 18, 3, 16, 22, 13, 5, 10},
	{5, 3, 9, 19, 6, 14, 15, 10, 21, 7, 12, 0, 20, 16, 23, 13, 1, 22, 8, 11, 4, 2, 17, 18},
	{18, 0, 1, 19, 16, 21, 4, 5, 2, 9, 23, 7, 20, 12, 22, 15, 3, 6, 8, 11, 13, 17, 14, 10},
	{15, 16, 21, 9, 19, 6, 12, 20, 13, 18, 8, 0, 10, 22, 3, 7, 23, 5, 4, 17, 11, 2, 14, 1},
	{3, 14, 20, 16, 15, 13, 8, 4, 1, 21, 10, 5, 12, 9, 23, 6, 0, 17, 19, 7, 11, 22, 2, 18},
	{9, 7, 23, 12, 0, 1, 4, 15, 19, 17, 10, 2, 22, 5, 16, 11, 3, 6, 21, 13, 20, 18, 8, 14},
	{1, 21, 19, 17, 15, 23, 10, 6, 9, 12, 11, 0, 4, 3, 8, 22, 7, 14, 16, 20, 18, 5, 13, 2},
	{4, 9, 22, 12, 23, 11, 7, 5, 6, 2, 21, 20, 18, 14, 1, 10, 3, 15, 13, 17, 16, 19, 8, 0},
	{1, 2, 3, 10, 17, 5, 4, 22, 12, 20, 14, 9, 0, 18, 23, 15, 7, 13, 21, 11, 8, 19, 16, 6},
	{20, 23, 0, 19, 8, 18, 11, 22, 15, 14, 6, 2, 4, 12, 13, 3, 17, 7, 21, 16, 1, 9, 5, 10},
	{23, 10, 17, 19, 9, 14, 6, 7, 16, 12, 15, 18, 0, 4, 11, 2, 1, 3, 8, 5, 20, 22, 13, 21},
	{15, 21, 6, 18, 11, 22, 8, 4, 1, 7, 19, 16, 5, 20, 3, 10, 14, 2, 17, 12, 0, 9, 23, 13},
	{14, 17, 10, 9, 1, 8, 11, 7, 23, 15, 0, 5, 20, 19, 2, 16, 13, 3, 6, 18, 22, 4, 12, 21},
	{19, 15, 6, 22, 0, 20, 23, 11, 17, 14, 13, 16, 10, 1, 21, 9, 2, 12, 4, 7, 18, 5, 3, 8},
	{6, 4, 19, 16, 21, 22, 23, 9, 8, 20, 3, 10, 11, 12, 18, 5, 14, 2, 13, 1, 7, 15, 0, 17},
	{3, 18, 22, 8, 6, 1, 2, 0, 12, 14, 16, 4, 7, 9, 5, 13, 23, 17, 21, 20, 19, 10, 11, 15},
};
#endif

const u16 gSwarmTableLength = NELEMS(gSwarmTable);
