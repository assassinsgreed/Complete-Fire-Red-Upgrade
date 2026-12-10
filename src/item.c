#include "defines.h"
#include "defines_battle.h"
#include "../include/field_weather.h"
#include "../include/item_menu.h"
#include "../include/list_menu.h"
#include "../include/menu.h"
#include "../include/menu_helpers.h"
#include "../include/new_menu_helpers.h"
#include "../include/money.h"
#include "../include/party_menu.h"
#include "../include/pokemon_summary_screen.h"
#include "../include/script.h"
#include "../include/shop.h"
#include "../include/string_util.h"
#include "../include/window.h"
#include "../include/item_icon.h"
#include "../include/constants/hold_effects.h"
#include "../include/constants/items.h"
#include "../include/constants/moves.h"
#include "../include/constants/pokedex.h"
#include "../include/constants/pokemon.h"
#include "../include/constants/songs.h"
#include "../include/constants/tutors.h"

#include "../include/new/catching.h"
#include "../include/new/character_customization.h"
#include "../include/new/dynamax.h"
#include "../include/new/item.h"
#include "../include/new/new_game_plus.h"
#include "../include/new/learn_move.h"
#include "../include/new/set_z_effect.h"
#include "../include/new/util.h"

/*
item.c
	handles all item related functions, such as returning hold effects, tm/hm expansion, etc.
*/

#define EOS 0xFF

struct BagMenuAlloc
{
	MainCallback exitCB;
	u8 itemOriginalLocation;
	u8 pocketSwitchMode:4;
	u8 itemMenuIcon:2;
	u8 inhibitItemDescriptionPrint:2;
	u16 contextMenuSelectedItem;
	u8 pocketScrollArrowsTask;
	u8 pocketSwitchArrowsTask;
	u8 nItems[3];
	u8 maxShowed[3];
	u8 data[4];
};

extern const u8 gMoveNames[][MOVE_NAME_LENGTH + 1];
extern const u8 gText_ThrowInOnePremierBall[];
extern const u8 gText_ThrowInPremierBalls[];
extern const u16 gItemsByType[];
extern struct BagMenuAlloc* sBagMenuDisplay; //0x203AD10
extern const u8* sBagContextMenuItemsPtr; //0x203AD24
extern u8 sBagContextMenuNumItems; //0x203AD28
extern u8 sItemDescriptionPocket; //0x203E053

//This file's functions:
static void StringAppendFullMoveName(u8* dst, const u8* src);

static s8 CompareBerries(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
static s8 CompareTMs(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
static s8 CompareItemsAlphabetically(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
static s8 CompareItemsByType(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
static s8 CompareItemsByMost(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
static s8 CompareItemsByLeast(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
static s8 CompareItemsByHavingValue(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2);
void MergeSort(struct ItemSlot* array, u32 low, u32 high, s8 (*comparator)(struct ItemSlot*, struct ItemSlot*));
void Merge(struct ItemSlot* arr, u32 l, u32 m, u32 r, s8 (*comparator)(struct ItemSlot*, struct ItemSlot*));
static void BagMenu_SortByName(u8 taskId);
static void BagMenu_SortByType(u8 taskId);
static void BagMenu_SortByMost(u8 taskId);
static void BagMenu_SortByLeast(u8 taskId);
static void BagMenu_SortByAmount(u8 taskId);
static void BagMenu_ConfirmSort(u8 taskId);
static void BagMenu_CancelSort(u8 taskId);
static void Task_SortFinish(u8 taskId);
static void FinishBagSortIntro(u8 taskId);
static u8 GetShownItemsPocketView(void);
static u16 GetItemsPocketSliceStart(void);
static void GroupItemsPocketByView(void);
static bool8 CanSwitchBagPocket(bool8 right);
static void ItemMenu_ToggleFreeSpace(u8 taskId);
void Bag_BuildListMenuTemplate(u8 pocket);
void PocketCalculateInitialCursorPosAndItemsAbove(u8 pocketId);
void ForceRedrawItemDescription(void);

//General Utility Functions
u16 SanitizeItemId(u16 itemId)
{
	if (itemId >= ITEMS_COUNT)
		return ITEM_NONE;

	return itemId;
}

const u8* ItemId_GetName(u16 itemId)
{
	u8* name = gItems[SanitizeItemId(itemId)].name;

	if (name[3] == 0x8 || name[3] == 0x9) //Expanded Item Names
		name = T1_READ_PTR(name);

	return name;
}

u8 ItemId_GetHoldEffect(u16 itemId)
{
	return gItems[SanitizeItemId(itemId)].holdEffect;
}

u8 ItemId_GetHoldEffectParam(u16 itemId)
{
	return gItems[SanitizeItemId(itemId)].holdEffectParam;
}

bool8 IsMegaStone(u16 item)
{
	return ItemId_GetHoldEffect(item) == ITEM_EFFECT_MEGA_STONE;
}

bool8 IsMail(u16 item)
{
    return gItemsByType[SanitizeItemId(item)] == ITEM_TYPE_MAIL;
}

bool8 IsPrimalOrb(u16 item)
{
	return ItemId_GetHoldEffect(item) == ITEM_EFFECT_PRIMAL_ORB;
}

bool8 IsZCrystal(u16 item)
{
	return ItemId_GetHoldEffect(item) == ITEM_EFFECT_Z_CRYSTAL;
}

bool8 IsTypeZCrystal(u16 item, u8 moveType)
{
	return IsZCrystal(item) && ItemId_GetHoldEffectParam(item) == moveType && !IsSpecialZCrystal(item);
}

bool8 IsBerry(u16 item)
{
	return GetPocketByItemId(item) == POCKET_BERRY_POUCH;
}

bool8 IsPinchBerryItemEffect(u8 itemEffect)
{
	switch (itemEffect) {
		case ITEM_EFFECT_ATTACK_UP:
		case ITEM_EFFECT_DEFENSE_UP:
		case ITEM_EFFECT_SPEED_UP:
		case ITEM_EFFECT_SP_ATTACK_UP:
		case ITEM_EFFECT_SP_DEFENSE_UP:
		case ITEM_EFFECT_CRITICAL_UP:
		case ITEM_EFFECT_RANDOM_STAT_UP:
		case ITEM_EFFECT_CUSTAP_BERRY:
		case ITEM_EFFECT_MICLE_BERRY:
			return TRUE;
	}

	return FALSE;
}

bool8 IsGem(u16 item)
{
	return ItemId_GetHoldEffect(item) == ITEM_EFFECT_GEM;
}

bool8 IsHealthRecoveryItem(u16 item)
{
	switch (gItemsByType[item])
	{
		case ITEM_TYPE_FULL_RESTORE:
		case ITEM_TYPE_MAX_POTION:
		case ITEM_TYPE_HYPER_POTION:
		case ITEM_TYPE_SUPER_POTION:
		case ITEM_TYPE_POTION:
		case ITEM_TYPE_REVIVE:
		case ITEM_TYPE_MOOMOO_MILK:
		case ITEM_TYPE_LEMONADE:
		case ITEM_TYPE_SODA_POP:
		case ITEM_TYPE_FRESH_WATER:
		case ITEM_TYPE_HERB_HEAL:
			return TRUE;
		default:
			return FALSE;
	}
}

bool8 IsStatusRecoveryItem(u16 item)
{
	switch (gItemsByType[item])
	{
		case ITEM_TYPE_FULL_HEAL:
		case ITEM_TYPE_FOOD_STATUS_RECOVERY:
		case ITEM_TYPE_STATUS_RECOVERY:
			return TRUE;
		default:
			return FALSE;
	}
}

bool8 IsPPRecoveryItem(u16 item)
{
	return gItemsByType[item] == ITEM_TYPE_PP_RECOVERY;
}

bool8 IsStatBoostDrink(u16 item)
{
	switch (gItemsByType[item])
	{
		case ITEM_TYPE_HP_UP:
		case ITEM_TYPE_PROTEIN:
		case ITEM_TYPE_IRON:
		case ITEM_TYPE_CALCIUM:
		case ITEM_TYPE_ZINC:
		case ITEM_TYPE_CARBOS:
			return TRUE;
		default:
			return FALSE;
	}
}

bool8 IsPPBoostDrink(u16 item)
{
	switch (gItemsByType[item])
	{
		case ITEM_TYPE_PP_UP:
		case ITEM_TYPE_PP_MAX:
			return TRUE;
		default:
			return FALSE;
	}
}

bool8 IsExpModifierItem(u16 item)
{
	return gItemsByType[item] == ITEM_TYPE_LEVEL_MODIFIER;
}

bool8 IsAbilityModifierItem(u16 item)
{
	return gItemsByType[item] == ITEM_TYPE_ABILITY_GIGANTAMAX_MODIFIER;
}

bool8 IsStatBoostWing(u16 item)
{
	switch (gItemsByType[item])
	{
		case ITEM_TYPE_HP_WING:
		case ITEM_TYPE_ATTACK_WING:
		case ITEM_TYPE_DEFENSE_WING:
		case ITEM_TYPE_SPATK_WING:
		case ITEM_TYPE_SPDEF_WING:
		case ITEM_TYPE_SPEED_WING:
			return TRUE;
		default:
			return FALSE;
	}
}

bool8 IsShard(u16 item)
{
	return gItemsByType[item] == ITEM_TYPE_SHARD;
}
	
bool8 IsTMHM(u16 item)
{
	return GetPocketByItemId(item) == POCKET_TM_CASE;
}

u8 TMIdFromItemId(u16 itemId)
{
	#ifdef EXPANDED_TMSHMS
	u8 tmNum = ItemId_GetMystery2(itemId);

	if (itemId == ITEM_NONE)
		return 255; //So blank items get put at the end
	else if (tmNum == 0)
		return itemId - ITEM_TM01_WORK_UP;
	else
		return tmNum-1;
	#else
		return itemId - ITEM_TM01_WORK_UP;
	#endif
}

u8 BerryIdFromItemId(u16 item)
{
	u8 secondaryId = ItemId_GetMystery2(item);
	if (secondaryId != 0)
		return secondaryId;

	if (item < ITEM_CHERI_BERRY
	||  item >= ITEM_ENIGMA_BERRY_OLD)
		return 255;

	return item - ITEM_CHERI_BERRY;
}

bool8 GetSetItemObtained(u16 item, u8 caseId)
{
	u8 index;
	u8 bit;
	u8 mask;
	
	index = item / 8;
	bit = item % 8;
	mask = 1 << bit;
	switch (caseId)
	{
		case FLAG_GET_OBTAINED:
			return gSaveBlock1->itemObtainedFlags[index] & mask;
		case FLAG_SET_OBTAINED:
			gSaveBlock1->itemObtainedFlags[index] |= mask;
	}
 
	return FALSE;
}

u8 ReformatItemDescription(u16 itemId, u8* dest, u8 maxWidth)
{
	//Requires dest be memset to 0xFF before calling!
	u8 count = 0;
	u8 k = 0;
	u8 numLines = 1;
	u8 buffer[150];
	u8* desc;
	u8* lineStart;
	
	desc = ItemId_GetDescription(itemId);
	StringExpandPlaceholders(buffer, desc);
	lineStart = dest;

	while (buffer[k] != EOS)
	{
		if (GetStringWidth(0, lineStart, 0) >= maxWidth)
		{
			do
			{
				//Go to end of previous word
				dest--;
				k--;
			} while (buffer[k] != CHAR_SPACE && buffer[k] != CHAR_NEWLINE);

			if (buffer[k + 1] != EOS) //String will continue on another line
			{
				*dest = CHAR_NEWLINE;
				numLines++;
			}

			count = 0;
			dest++;
			k++;
			lineStart = dest;
			continue;
		}

		*dest = buffer[k];
		if (buffer[k] == CHAR_NEWLINE)
		{
			if (buffer[k - 1] != CHAR_SPACE) //Don't double space
				*dest = CHAR_SPACE;
			else
				dest--; //Don't change curr position
		}

		dest++;
		k++;
		count++;
	}

	// finish string
	*dest = EOS;

	return numLines;
}

//////////////////////////TM + HMs////////////////////////////////////////////////
#ifdef EXPANDED_TMSHMS
	typedef u32 TM_HM_T[4]; //extern const u32 gTMHMLearnsets[NUM_SPECIES][4];
#else
	typedef u32 TM_HM_T[2]; //extern const u32 gTMHMLearnsets[NUM_SPECIES][2];
#endif

#if (NUM_MOVE_TUTORS > 64) //Round up to the nearest multiple of 32
	typedef u32 ExpandedTutor_T[(NUM_MOVE_TUTORS % 32 != 0) ? NUM_MOVE_TUTORS / 32 + 1 : NUM_MOVE_TUTORS / 32]; //extern const u32 gTutorMoves[NUM_SPECIES][];
#else
	typedef u32 ExpandedTutor_T[2]; //extern const u32 gTutorMoves[NUM_SPECIES][2];
#endif

#define gTMHMLearnsets ((TM_HM_T*) *((u32*) 0x8043C68))
#define gTutorLearnsets ((ExpandedTutor_T*) *((u32*) 0x8120C30))

u32 CanMonLearnTMHM(struct Pokemon* mon, u8 tm)
{
	u16 species = GetMonData(mon, MON_DATA_SPECIES2, 0);
	if (species == SPECIES_EGG)
	{
		return 0;
	}

	u32 mask;
	if (tm < 32)
	{
		mask = 1 << tm;
		return (gTMHMLearnsets[species][0] & mask) != 0 ? TRUE : FALSE;
	}
	else if (tm >= 32 && tm < 64)
	{
		mask = 1 << (tm - 32);
		return (gTMHMLearnsets[species][1] & mask) != 0 ? TRUE : FALSE;
	}
	#ifdef EXPANDED_TMSHMS
	else if (tm >= 64 && tm < 96)
	{
		mask = 1 << (tm - 64);
		return (gTMHMLearnsets[species][2] & mask) != 0 ? TRUE : FALSE;
	}
	else if (tm >= 96 && tm < 128)
	{
		mask = 1 << (tm - 96);
		return (gTMHMLearnsets[species][3] & mask) != 0 ? TRUE : FALSE;
	}
	#endif
	else
		return 0;
}

#ifdef EXPANDED_MOVE_TUTORS

bool8 CanMonLearnTutorMove(struct Pokemon* mon, u8 tutorId)
{
	u32 mask;
	u16 species = GetMonData(mon, MON_DATA_SPECIES, NULL);

	if (tutorId < NUM_MOVE_TUTORS)
	{
		if (tutorId < 32)
		{
			mask = 1 << tutorId;
			return (gTutorLearnsets[species][0] & mask) != 0 ? TRUE : FALSE;
		}
		else if (tutorId >= 32 && tutorId < 64)
		{
			mask = 1 << (tutorId - 32);
			return (gTutorLearnsets[species][1] & mask) != 0 ? TRUE : FALSE;
		}
	#if (NUM_MOVE_TUTORS > 64)
		else if (tutorId >= 64 && tutorId < 96)
		{
			mask = 1 << (tutorId - 64);
			return (gTutorLearnsets[species][2] & mask) != 0 ? TRUE : FALSE;
		}
	#endif
	#if (NUM_MOVE_TUTORS > 96)
		else if (tutorId >= 96 && tutorId < 128)
		{
			mask = 1 << (tutorId - 96);
			return (gTutorLearnsets[species][3] & mask) != 0 ? TRUE : FALSE;
		}
	#endif
	#if (NUM_MOVE_TUTORS > 128)
		else if (tutorId >= 128 && tutorId < 160)
		{
			mask = 1 << (tutorId - 128);
			return (gTutorLearnsets[species][4] & mask) != 0 ? TRUE : FALSE;
		}
	#endif
	#if (NUM_MOVE_TUTORS > 160)
		else if (tutorId >= 160 && tutorId < 192)
		{
			mask = 1 << (tutorId - 128);
			return (gTutorLearnsets[species][5] & mask) != 0 ? TRUE : FALSE;
		}
	#endif
	}

	//Special move tutors not stored in a table
	
	// Do not proceed if the pokemon is one of the Amethyst species that cannot learn TMs/Tutor moves
	if (species == SPECIES_EGG ||
		species == SPECIES_BLIPBUG ||
		species == SPECIES_COMBEE ||
		species == SPECIES_COSMOG ||
		species == SPECIES_COSMOEM ||
		species == SPECIES_DITTO ||
		species == SPECIES_MAGIKARP ||
		species == SPECIES_WOBBUFFET ||
		species == SPECIES_WYNAUT ||
		// Personal preference: Pokemon that can change type on form change
		species == SPECIES_SILVALLY ||
		species == SPECIES_SILVALLY_FIRE ||
		species == SPECIES_SILVALLY_WATER ||
		species == SPECIES_SILVALLY_GRASS ||
		species == SPECIES_SILVALLY_FIGHT ||
		species == SPECIES_SILVALLY_FLYING ||
		species == SPECIES_SILVALLY_POISON ||
		species == SPECIES_SILVALLY_ELECTRIC ||
		species == SPECIES_SILVALLY_GROUND ||
		species == SPECIES_SILVALLY_PSYCHIC ||
		species == SPECIES_SILVALLY_ROCK ||
		species == SPECIES_SILVALLY_ICE ||
		species == SPECIES_SILVALLY_BUG ||
		species == SPECIES_SILVALLY_DRAGON ||
		species == SPECIES_SILVALLY_GHOST ||
		species == SPECIES_SILVALLY_DARK ||
		species == SPECIES_SILVALLY_STEEL ||
		species == SPECIES_SILVALLY_FAIRY ||
		species == SPECIES_ROTOM ||
		species == SPECIES_ROTOM_FAN ||
		species == SPECIES_ROTOM_FROST ||
		species == SPECIES_ROTOM_HEAT ||
		species == SPECIES_ROTOM_MOW ||
		species == SPECIES_ROTOM_WASH ||
		species == SPECIES_SHAYMIN_SKY)  
		{
			return FALSE;
		}

	u16 dexNum = SpeciesToNationalPokedexNum(species);
	switch (tutorId) {
		case TUTOR_SPECIAL_DRACO_METEOR:
			return GetMonData(mon, MON_DATA_FRIENDSHIP, NULL) >= MAX_FRIENDSHIP
				&& (gBaseStats[species].type1 == TYPE_DRAGON
				 || gBaseStats[species].type2 == TYPE_DRAGON);
		#ifdef NATIONAL_DEX_KELDEO
		case TUTOR_SPECIAL_SECRET_SWORD:
			return dexNum == NATIONAL_DEX_KELDEO;
		#endif
		#ifdef NATIONAL_DEX_MELOETTA
		case TUTOR_SPECIAL_RELIC_SONG:
			return dexNum == NATIONAL_DEX_MELOETTA;
		#endif
		#if (defined NATIONAL_DEX_PICHU && defined NATIONAL_DEX_PIKACHU && defined NATIONAL_DEX_RAICHU)
		case TUTOR_SPECIAL_VOLT_TACKLE:
			return dexNum == NATIONAL_DEX_PICHU
				|| dexNum == NATIONAL_DEX_PIKACHU
				|| dexNum == NATIONAL_DEX_RAICHU
				#ifdef UNBOUND
				|| dexNum == NATIONAL_DEX_SHINX
				|| dexNum == NATIONAL_DEX_LUXIO
				|| dexNum == NATIONAL_DEX_LUXRAY
				|| dexNum == NATIONAL_DEX_BLITZLE
				|| dexNum == NATIONAL_DEX_ZEBSTRIKA
				#endif
				;
		#endif
		#ifdef NATIONAL_DEX_RAYQUAZA
		case TUTOR_SPECIAL_DRAGON_ASCENT:
			return dexNum == NATIONAL_DEX_RAYQUAZA;
		#endif
		#ifdef NATIONAL_DEX_ZYGARDE
		case TUTOR_SPECIAL_THOUSAND_ARROWS:
		case TUTOR_SPECIAL_THOUSAND_WAVES:
		case TUTOR_SPECIAL_CORE_ENFORCER:
			return dexNum == NATIONAL_DEX_ZYGARDE;
		#endif
		case TUTOR_SPECIAL_STEEL_BEAM:
			return gBaseStats[species].type1 == TYPE_STEEL
				|| gBaseStats[species].type2 == TYPE_STEEL
			#ifdef NATIONAL_DEX_SILVALLY
				|| dexNum == NATIONAL_DEX_SILVALLY
			#endif
			#ifdef NATIONAL_DEX_ZACIAN
				|| dexNum == NATIONAL_DEX_ZACIAN
			#endif
			#ifdef NATIONAL_DEX_ZAMAZENTA
				|| dexNum == NATIONAL_DEX_ZAMAZENTA
			#endif
				;
		case TUTOR_SPECIAL_ASSIST:
		case TUTOR_SPECIAL_SECRETPOWER:
		case TUTOR_SPECIAL_PAYDAY:
			return gBaseStats[species].type1 == TYPE_NORMAL
				|| gBaseStats[species].type2 == TYPE_NORMAL;
		case TUTOR_SPECIAL_FLAMEBURST:
		case TUTOR_SPECIAL_MYSTICALFIRE:
		case TUTOR_SPECIAL_INCINERATE:
			return gBaseStats[species].type1 == TYPE_FIRE
				|| gBaseStats[species].type2 == TYPE_FIRE;
		case TUTOR_SPECIAL_AQUARING:
		case TUTOR_SPECIAL_BRINE:
		case TUTOR_SPECIAL_RAZORSHELL:
			return gBaseStats[species].type1 == TYPE_WATER
				|| gBaseStats[species].type2 == TYPE_WATER;
		case TUTOR_SPECIAL_SPARK:
		case TUTOR_SPECIAL_SHOCKWAVE:
		case TUTOR_SPECIAL_PARABOLICCHARGE:
			return gBaseStats[species].type1 == TYPE_ELECTRIC
				|| gBaseStats[species].type2 == TYPE_ELECTRIC;
		case TUTOR_SPECIAL_COTTONSPORE:
		case TUTOR_SPECIAL_FORESTSCURSE:
		case TUTOR_SPECIAL_MEGADRAIN:
			return gBaseStats[species].type1 == TYPE_GRASS
				|| gBaseStats[species].type2 == TYPE_GRASS;
		case TUTOR_SPECIAL_ICESHARD:
		case TUTOR_SPECIAL_FREEZEDRY:
		case TUTOR_SPECIAL_AURORABEAM:
			return gBaseStats[species].type1 == TYPE_ICE
				|| gBaseStats[species].type2 == TYPE_ICE;
		case TUTOR_SPECIAL_KARATECHOP:
		case TUTOR_SPECIAL_VACUUMWAVE:
		case TUTOR_SPECIAL_STORMTHROW:
			return gBaseStats[species].type1 == TYPE_FIGHTING
				|| gBaseStats[species].type2 == TYPE_FIGHTING;
		case TUTOR_SPECIAL_SLUDGE:
		case TUTOR_SPECIAL_ACIDSPRAY:
		case TUTOR_SPECIAL_COIL:
			return gBaseStats[species].type1 == TYPE_POISON
				|| gBaseStats[species].type2 == TYPE_POISON;
		case TUTOR_SPECIAL_MUDSHOT:
		case TUTOR_SPECIAL_SPIKES:
		case TUTOR_SPECIAL_MAGNITUDE:
			return gBaseStats[species].type1 == TYPE_GROUND
				|| gBaseStats[species].type2 == TYPE_GROUND;
		case TUTOR_SPECIAL_CHATTER:
		case TUTOR_SPECIAL_PLUCK:
		case TUTOR_SPECIAL_SKYDROP:
			return gBaseStats[species].type1 == TYPE_FLYING
				|| gBaseStats[species].type2 == TYPE_FLYING;
		case TUTOR_SPECIAL_HEALBLOCK:
		case TUTOR_SPECIAL_PSYWAVE:
		case TUTOR_SPECIAL_MAGICPOWDER:
			return gBaseStats[species].type1 == TYPE_PSYCHIC
				|| gBaseStats[species].type2 == TYPE_PSYCHIC;
		case TUTOR_SPECIAL_FURYCUTTER:
		case TUTOR_SPECIAL_FELLSTINGER:
		case TUTOR_SPECIAL_RAGEPOWDER:
			return gBaseStats[species].type1 == TYPE_BUG
				|| gBaseStats[species].type2 == TYPE_BUG;
		case TUTOR_SPECIAL_ROLLOUT:
		case TUTOR_SPECIAL_WIDEGUARD:
		case TUTOR_SPECIAL_ANCIENTPOWER:
			return gBaseStats[species].type1 == TYPE_ROCK
				|| gBaseStats[species].type2 == TYPE_ROCK;
		case TUTOR_SPECIAL_DESTINYBOND:
		case TUTOR_SPECIAL_SHADOWSNEAK:
		case TUTOR_SPECIAL_GRUDGE:
			return gBaseStats[species].type1 == TYPE_GHOST
				|| gBaseStats[species].type2 == TYPE_GHOST;
		case TUTOR_SPECIAL_BREAKINGSWIPE:
		case TUTOR_SPECIAL_SCALESHOT:
		case TUTOR_SPECIAL_DRAGONRUSH:
			return gBaseStats[species].type1 == TYPE_DRAGON
				|| gBaseStats[species].type2 == TYPE_DRAGON;
		case TUTOR_SPECIAL_FAKETEARS:
		case TUTOR_SPECIAL_SUCKERPUNCH:
		case TUTOR_SPECIAL_PURSUIT:
			return gBaseStats[species].type1 == TYPE_DARK
				|| gBaseStats[species].type2 == TYPE_DARK;
		case TUTOR_SPECIAL_AUTOMIZE:
		case TUTOR_SPECIAL_METALBURST:
		case TUTOR_SPECIAL_HEAVYSLAM:
			return gBaseStats[species].type1 == TYPE_STEEL
				|| gBaseStats[species].type2 == TYPE_STEEL;
		case TUTOR_SPECIAL_CRAFTYSHIELD:
		case TUTOR_SPECIAL_DRAININGKISS:
		case TUTOR_SPECIAL_SPIRITBREAK:
			return gBaseStats[species].type1 == TYPE_FAIRY
				|| gBaseStats[species].type2 == TYPE_FAIRY;
	}

	return FALSE;
}

u16 GetExpandedTutorMove(u8 tutorId)
{
	switch (tutorId) {
		case TUTOR_SPECIAL_DRACO_METEOR:
			return MOVE_DRACOMETEOR;
		case TUTOR_SPECIAL_SECRET_SWORD:
			return MOVE_SECRETSWORD;
		case TUTOR_SPECIAL_RELIC_SONG:
			return MOVE_RELICSONG;
		case TUTOR_SPECIAL_VOLT_TACKLE:
			return MOVE_VOLTTACKLE;
		case TUTOR_SPECIAL_DRAGON_ASCENT:
			return MOVE_DRAGONASCENT;
		case TUTOR_SPECIAL_THOUSAND_ARROWS:
			return MOVE_THOUSANDARROWS;
		case TUTOR_SPECIAL_THOUSAND_WAVES:
			return MOVE_THOUSANDWAVES;
		case TUTOR_SPECIAL_CORE_ENFORCER:
			return MOVE_COREENFORCER;
		case TUTOR_SPECIAL_STEEL_BEAM:
			return MOVE_STEELBEAM;
		case TUTOR_SPECIAL_ASSIST:
			return MOVE_ASSIST;
		case TUTOR_SPECIAL_SECRETPOWER:
			return MOVE_SECRETPOWER;
		case TUTOR_SPECIAL_PAYDAY:
			return MOVE_PAYDAY;
		case TUTOR_SPECIAL_FLAMEBURST:
			return MOVE_FLAMEBURST;
		case TUTOR_SPECIAL_MYSTICALFIRE:
			return MOVE_MYSTICALFIRE;
		case TUTOR_SPECIAL_INCINERATE:
			return MOVE_INCINERATE;
		case TUTOR_SPECIAL_AQUARING:
			return MOVE_AQUARING;
		case TUTOR_SPECIAL_BRINE:
			return MOVE_BRINE;
		case TUTOR_SPECIAL_RAZORSHELL:
			return MOVE_RAZORSHELL;
		case TUTOR_SPECIAL_SPARK:
			return MOVE_SPARK;
		case TUTOR_SPECIAL_SHOCKWAVE:
			return MOVE_SHOCKWAVE;
		case TUTOR_SPECIAL_PARABOLICCHARGE:
			return MOVE_PARABOLICCHARGE;
		case TUTOR_SPECIAL_COTTONSPORE:
			return MOVE_COTTONSPORE;
		case TUTOR_SPECIAL_FORESTSCURSE:
			return MOVE_FORESTSCURSE;
		case TUTOR_SPECIAL_MEGADRAIN:
			return MOVE_MEGADRAIN;
		case TUTOR_SPECIAL_ICESHARD:
			return MOVE_ICESHARD;
		case TUTOR_SPECIAL_FREEZEDRY:
			return MOVE_FREEZEDRY;
		case TUTOR_SPECIAL_AURORABEAM:
			return MOVE_AURORABEAM;
		case TUTOR_SPECIAL_KARATECHOP:
			return MOVE_KARATECHOP;
		case TUTOR_SPECIAL_VACUUMWAVE:
			return MOVE_VACUUMWAVE;
		case TUTOR_SPECIAL_STORMTHROW:
			return MOVE_STORMTHROW;
		case TUTOR_SPECIAL_SLUDGE:
			return MOVE_SLUDGE;
		case TUTOR_SPECIAL_ACIDSPRAY:
			return MOVE_ACIDSPRAY;
		case TUTOR_SPECIAL_COIL:
			return MOVE_COIL;
		case TUTOR_SPECIAL_MUDSHOT:
			return MOVE_MUDSHOT;
		case TUTOR_SPECIAL_SPIKES:
			return MOVE_SPIKES;
		case TUTOR_SPECIAL_MAGNITUDE:
			return MOVE_MAGNITUDE;
		case TUTOR_SPECIAL_CHATTER:
			return MOVE_CHATTER;
		case TUTOR_SPECIAL_PLUCK:
			return MOVE_PLUCK;
		case TUTOR_SPECIAL_SKYDROP:
			return MOVE_SKYDROP;
		case TUTOR_SPECIAL_HEALBLOCK:
			return MOVE_HEALBLOCK;
		case TUTOR_SPECIAL_PSYWAVE:
			return MOVE_PSYWAVE;
		case TUTOR_SPECIAL_MAGICPOWDER:
			return MOVE_MAGICPOWDER;
		case TUTOR_SPECIAL_FURYCUTTER:
			return MOVE_FURYCUTTER;
		case TUTOR_SPECIAL_FELLSTINGER:
			return MOVE_FELLSTINGER;
		case TUTOR_SPECIAL_RAGEPOWDER:
			return MOVE_RAGEPOWDER;
		case TUTOR_SPECIAL_ROLLOUT:
			return MOVE_ROLLOUT;
		case TUTOR_SPECIAL_WIDEGUARD:
			return MOVE_WIDEGUARD;
		case TUTOR_SPECIAL_ANCIENTPOWER:
			return MOVE_ANCIENTPOWER;
		case TUTOR_SPECIAL_DESTINYBOND:
			return MOVE_DESTINYBOND;
		case TUTOR_SPECIAL_SHADOWSNEAK:
			return MOVE_SHADOWSNEAK;
		case TUTOR_SPECIAL_GRUDGE:
			return MOVE_GRUDGE;
		case TUTOR_SPECIAL_BREAKINGSWIPE:
			return MOVE_BREAKINGSWIPE;
		case TUTOR_SPECIAL_SCALESHOT:
			return MOVE_SCALESHOT;
		case TUTOR_SPECIAL_DRAGONRUSH:
			return MOVE_DRAGONRUSH;
		case TUTOR_SPECIAL_FAKETEARS:
			return MOVE_FAKETEARS;
		case TUTOR_SPECIAL_SUCKERPUNCH:
			return MOVE_SUCKERPUNCH;
		case TUTOR_SPECIAL_PURSUIT:
			return MOVE_PURSUIT;
		case TUTOR_SPECIAL_AUTOMIZE:
			return MOVE_AUTOTOMIZE;
		case TUTOR_SPECIAL_METALBURST:
			return MOVE_METALBURST;
		case TUTOR_SPECIAL_HEAVYSLAM:
			return MOVE_HEAVYSLAM;
		case TUTOR_SPECIAL_CRAFTYSHIELD:
			return MOVE_CRAFTYSHIELD;
		case TUTOR_SPECIAL_DRAININGKISS:
			return MOVE_DRAININGKISS;
		case TUTOR_SPECIAL_SPIRITBREAK:
			return MOVE_SPIRITBREAK;
		default:
			if (tutorId >= NUM_MOVE_TUTORS)
				return MOVE_NONE;
			else
				return gTutorMoves[tutorId];
	}
}

#endif

u8 TryHandleExcuseForDracoMeteorTutor(unusedArg struct Pokemon* mon)
{
#ifdef EXPANDED_MOVE_TUTORS
	u8 tutorId = Var8005;

	if (tutorId == TUTOR_SPECIAL_DRACO_METEOR)
	{
		u16 species = GetMonData(mon, MON_DATA_SPECIES2, NULL);
		Var8005 = 1;

		if (species == SPECIES_EGG)
			Var8005 = 6;
		else if (gBaseStats[species].type1 != TYPE_DRAGON
		&&  gBaseStats[species].type2 != TYPE_DRAGON)
			Var8005 = 3;
		else if (GetMonData(mon, MON_DATA_FRIENDSHIP, NULL) < MAX_FRIENDSHIP) //Dragon-type not at max friendship
			Var8005 = 5;

		return 1;
	}
#endif

	return 0;
}

u8 TryHandleExcuseForDracoMeteorTutorAlreadyKnow(void)
{
#ifdef EXPANDED_MOVE_TUTORS
	u8 tutorId = Var8005;

	if (tutorId == TUTOR_SPECIAL_DRACO_METEOR)
	{
		Var8005 = 2;
		return 1;
	}
#endif

	return 0;
}

void CancelPartyMenuLearnTutor(u8 taskId)
{
	gTasks[taskId].func = (void*) 0x81255BD;
}

// item ID to Tm number to Move ID
//		use secondary ID for tm indices if expanded
u16 ItemIdToBattleMoveId(u16 item)
{
	return gTMHMMoves[TMIdFromItemId(item)];
}

//Function to fix tm move names that are full length in the bag
static void StringAppendFullMoveName(u8* dst, const u8* src)
{
	s8 i;

	if (NUM_HMS >= 10)
		i = -2;
	else
		i = -1;

	while (i < MOVE_NAME_LENGTH)
	{
		dst++;
		i++;
	}

	StringCopy(dst, src);
	dst++;
	u8 end = 0xFF;
	StringAppend(dst, &end);
}

void CopyTMName(u8* dst, u16 itemId)
{
	StringCopy(dst, gMoveNames[ItemIdToBattleMoveId(itemId)]);
}

void LoadTMNameWithNo(u8* dst, u16 itemId)
{
	#ifdef EXPANDED_TMSHMS
	u8 tmNum = ItemId_GetMystery2(itemId);
	#else
	u8 tmNum = (itemId - ITEM_TM01_WORK_UP) + 1;
	#endif

	StringCopy(gStringVar4, (void*) 0x84166FF);

	if (tmNum > NUM_TMS)
	{
		// HM
		u8 hmNum = tmNum - NUM_TMS;
		StringAppend(gStringVar4, (void*) 0x8463178);
		StringAppend(gStringVar4, (void*) 0x8416226);
		if (NUM_HMS < 10)
			ConvertIntToDecimalStringN(&gStringVar1[0], hmNum, 2, 1);
		else
			ConvertIntToDecimalStringN(&gStringVar1[0], hmNum, 2, 2);
	}
	else
	{
		// TM
		StringAppend(gStringVar4, (void*) 0x8416226);
		if (NUM_TMS < 100)
			ConvertIntToDecimalStringN(gStringVar1, tmNum, 2, 2);
		else
			ConvertIntToDecimalStringN(gStringVar1, tmNum, 2, 3);
	}

	StringAppend(gStringVar4, gStringVar1);
	StringAppend(gStringVar4, (void*) 0x846317C);
	StringAppend(gStringVar4, (void*) 0x8416703);

	if (StringLength(gMoveNames[ItemIdToBattleMoveId(itemId)]) == MOVE_NAME_LENGTH && tmNum > NUM_TMS)
		StringAppendFullMoveName(gStringVar4, gMoveNames[ItemIdToBattleMoveId(itemId)]);
	else
		StringAppend(gStringVar4, gMoveNames[ItemIdToBattleMoveId(itemId)]);

	StringCopy(dst, gStringVar4);
}


// Assumes no HMs will be in the mart...
void LoadTmHmNameInMart(u16 item)
{
	u8 tmNum;

	#ifdef EXPANDED_TMSHMS
		tmNum = ItemId_GetMystery2(item);
		if (NUM_TMS < 100)
			ConvertIntToDecimalStringN(&gStringVar1[0], tmNum, 2, 2);
		else
			ConvertIntToDecimalStringN(&gStringVar1[0], tmNum, 2, 3);
	#else
		tmNum = (item - ITEM_TM01_WORK_UP) + 1;
		ConvertIntToDecimalStringN(&gStringVar1[0], tmNum, 2, 2);
	#endif
}

extern u8* gMoveDescriptions[];
void* LoadTmHmMartDescription(u16 item)
{
	if (GetPocketByItemId(item) == POCKET_TM_HM)
		return gMoveDescriptions[ItemIdToBattleMoveId(item)-1];
	else
		return ItemId_GetDescription(item);
}

u8 CanMonLearnTMTutor(struct Pokemon* mon, u16 item, u8 tutor)
{
	u16 move;

	if (GetMonData(mon, MON_DATA_IS_EGG, NULL))
		return CANNOT_LEARN_MOVE_IS_EGG;

	//if (item >= ITEM_TM01_WORK_UP)
	if (GetPocketByItemId(item) == POCKET_TM_HM)
	{
		//if (CanMonLearnTMHM(mon, item - ITEM_TM01_WORK_UP))
		if (CanMonLearnTMHM(mon, TMIdFromItemId(item)))
			move = ItemIdToBattleMoveId(item);
		else
			return CANNOT_LEARN_MOVE;
		//do {} while (0); // :morphon:
	}
	#ifdef EXPANDED_MOVE_TUTORS
	else if (!CanMonLearnTutorMove(mon, tutor))
	{
		return CANNOT_LEARN_MOVE;
	}
	else
	{
		move = GetExpandedTutorMove(tutor);
	}
	#else
	else if (!CanLearnTutorMove(mon->species, tutor))
	{
		return CANNOT_LEARN_MOVE;
	}
	else
	{
		move = GetTutorMove(tutor);
	}
	#endif

	if (MonKnowsMove(mon, move))
		return ALREADY_KNOWS_MOVE;
	else
		return CAN_LEARN_MOVE;
}

//08125a90
//080441b8
bool8 CheckIsHmMove(u16 move)
{
	#ifdef DELETABLE_HMS
		++move; //So compiler doesn't complain
		return FALSE;
	#else
		for (u16 i = NUM_TMS; i < NUM_TMSHMS; ++i)
		{
			if (move == gTMHMMoves[i])
				return TRUE;
		}
		return FALSE;
	#endif
}

bool8 CheckTmHmInFront(u16 item)
{
	#ifdef TMS_BEFORE_HMS
	if (TMIdFromItemId(item) > NUM_TMS)
		return TRUE;
	#else
	if (TMIdFromItemId(item) < NUM_TMS)
		return TRUE;
	#endif
	return FALSE;
}

u8 CheckDiscIsTmHm(struct Sprite* disc, u16 itemId)
{
	#ifdef EXPANDED_TMSHMS
	if (TMIdFromItemId(itemId) >= NUM_TMS)
		StartSpriteAnim(disc, 1);
	else
		StartSpriteAnim(disc, 0);
	#else
	if (itemId <= ITEM_TM50_OVERHEAT)
		StartSpriteAnim(disc, 0);
	else
		StartSpriteAnim(disc, 1);
	#endif

	return ItemId_GetMystery2(itemId);
}

u8 TmHMDiscPosition(unusedArg struct Sprite* disc, u8 tmId)
{
	u8 num;
	if (tmId <= NUM_TMS)
		num = tmId + 8;
	else
		num = tmId - NUM_TMS;

	#ifdef EXPANDED_TMSHMS
		num /= 2;
	#endif

	return num;
}

bool8 CheckReusableTMs(u16 item)
{
	#ifdef REUSABLE_TMS
		if (TMIdFromItemId(item) >= 0)
			return TRUE;
		else
			return FALSE;
	#else
		if (item > ITEM_TM50_OVERHEAT)
			return TRUE;
		else
			return FALSE;
	#endif
}

u8 CheckHmSymbol(u16 item)
{
	#ifdef EXPANDED_TMSHMS
		#ifdef REUSABLE_TMS
			if (TMIdFromItemId(item) < NUM_TMS)
				return 2;	//no HM symbol or quantity
			else
				return 0;	//HM symbol, no quantity
		#else
			if (TMIdFromItemId(item) < NUM_TMS)
				return 1;	//no HM symbol, show quantity
			else
				return 0;	//HM symbol, no qty
		#endif
	#else
		#ifdef REUSABLE_TMS
			if (ItemIsUnique(item) > 0)
				return 0;	//HM symbol, no quantity
			else
				return 2;	//no HM symbol or quantity
		#else
			if (ItemIsUnique(item) > 0)
				return 0;	//HM symbol, no quantity
			else
				return 1;	//no HM symbol, show qty
		#endif
	#endif
}

bool8 CheckSellTmHm(u16 item)
{
	#ifdef REUSABLE_TMS
		if (GetPocketByItemId(item) == POCKET_TM_HM)
			return FALSE;
		else
		{
			if (ItemId_GetPrice(item) == 0)
				return FALSE;
			else
				return TRUE;
		}
	#else
		if (ItemId_GetPrice(item) == 0)
			return FALSE;
		else
			return TRUE;
	#endif
}

extern const u8 gText_SingleTmBuy[];
void CheckTmPurchase(u16 item, u8 taskId)
{
	CopyItemName(item, &gStringVar1[0]);
	#ifdef REUSABLE_TMS
		if (GetPocketByItemId(item) == POCKET_TM_HM)
		{
			ConvertIntToDecimalStringN(&gStringVar2[0], ItemId_GetPrice(item), 3, 8);
			StringCopy(&gStringVar3[0], gMoveNames[ItemIdToBattleMoveId(item)]);
			BuyMenuDisplayMessage(taskId, &gText_SingleTmBuy[0], BuyMenuConfirmPurchase);
		}
		else
			BuyMenuDisplayMessage(taskId, (void*) 0x8416766, Task_BuyHowManyDialogueInit);
	#else
		BuyMenuDisplayMessage(taskId, (void*) 0x8416766, Task_BuyHowManyDialogueInit);
	#endif
}


extern const u8 gText_AlreadyOwnTM[];
bool8 CheckBuyableTm(u16 item, u8 taskId)
{
	#ifdef REUSABLE_TMS
		if (GetPocketByItemId(item) == POCKET_TM_HM && CheckBagHasItem(item, 1))
		{
			BuyMenuDisplayMessage(taskId, &gText_AlreadyOwnTM[0], BuyMenuReturnToItemList);
			return TRUE;
		}
		else
		{
			u32 price = ItemId_GetPrice(item);
			gShopData.itemPrice = price;
			if (IsEnoughMoney(&gSaveBlock1->money, price))
				return FALSE;
			else
			{
				BuyMenuDisplayMessage(taskId, (void*) 0x8416842, BuyMenuReturnToItemList);
				return TRUE;
			}
		}
	#else
		u32 price = ItemId_GetPrice(item);
		gShopData.itemPrice = price;
		if (IsEnoughMoney(&gSaveBlock1->money, price))
			return FALSE;
		else
		{
			BuyMenuDisplayMessage(taskId, (void*) 0x8416842, BuyMenuReturnToItemList);
			return TRUE;
		}
	#endif
}

extern const u8 gText_Purchased[];
extern const u8 gText_PlayerUsedVar2[];
void PrintTmPriceOrPurchased(u8 windowId, u16 item, u8 y)
{
	s32 x;
	u8 *loc;
	
	#ifdef REUSABLE_TMS
		if (GetPocketByItemId(item) == POCKET_TM_CASE && CheckBagHasItem(item, 1))
		{
			#ifdef UNBOUND
			BuyMenuPrint(windowId, 0, gText_Purchased, 0x58, y, 0, 0, 0xFF, 0);
			#else
			BuyMenuPrint(windowId, 0, gText_Purchased, 0x58, y, 0, 0, 0xFF, 1);
			#endif
			return;
		}
	#endif
	
	ConvertIntToDecimalStringN(gStringVar1, ItemId_GetPrice(item), 0, 5);
	x = 5 - StringLength(gStringVar1);
	loc = gStringVar4;
	while (x-- != 0)
		*loc++ = 0;
	
	StringExpandPlaceholders(loc, (void*) 0x841697A);
	#ifdef UNBOUND
	BuyMenuPrint(windowId, 0, gStringVar4, 0x66, y, 0, 0, 0xFF, 0);
	#else
	BuyMenuPrint(windowId, 0, gStringVar4, 0x66, y, 0, 0, 0xFF, 1);
	#endif
}

u8 CheckSingleBagTm(unusedArg u16 item)
{
	#ifdef REUSABLE_TMS
		if (GetPocketByItemId(item) == POCKET_TM_HM)
			return 1;
		else
			return 0xFF;
	#else
		return 0xFF;
	#endif
}

extern const u16 Fairy_TM_DiskPal[];
const void* FixTmHmDiscPalette(u8 type)
{
	if (type == TYPE_FAIRY)
		return &Fairy_TM_DiskPal[0];
	else
		return 0;
}

void NewTMReplaceMove(struct Pokemon* mon, u16 move)
{
	u8 moveIdx = GetMoveSlotToReplace();

	#ifdef TMS_DONT_RESTORE_PP
	u8 oldPP = GetMonData(mon, MON_DATA_PP1 + moveIdx, NULL);
	#endif

	RemoveMonPPBonus(mon, moveIdx);
	SetMonMoveSlot(mon, move, moveIdx);
	AdjustFriendship(mon, FRIENDSHIP_EVENT_LEARN_TMHM);

	#ifdef TMS_DONT_RESTORE_PP
	s16* moves = &gPartyMenu.data1;
	if (moves[1] == 0) //Teaching TM only
	{
		if (oldPP < GetMonData(mon, MON_DATA_PP1 + moveIdx, NULL))
			SetMonData(mon, MON_DATA_PP1 + moveIdx, &oldPP); //Don't restore any PP
	}
	#endif
}

#define GetMartFontId ((u8 (*)(void)) (0x809B56C | 1))
#define ShowShopMenuAfterExitingBuyOrSellMenu ((TaskFunc) (0x809ADC0 | 1))
#define gText_AnythingElseICanHelp ((const u8*) 0x841689E)
#define CB2_BagMenuRun ((MainCallback) (0x8107EE0 | 1))
#define CB2_TMCaseIdle ((MainCallback) (0x8131864 | 1))
#define CB2_BerryPouchIdle ((MainCallback) (0x813CE00 | 1))
#define sTMCaseOpenedFrom (*(u8*) 0x203B110)
#define sBerryPouchOpenedFrom (*(u8*) 0x203F374)
#define OPENED_TO_SELL 2 //For both; the bag opens them with it at 0x810A65C and 0x810A670

//These follow "Turned over the X worth $Y.", which is narration
#define Task_FinalizeSaleToShop ((TaskFunc) (0x810A9D4 | 1))
#define Task_FinalizeSaleToShop_TMCase ((TaskFunc) (0x8132D34 | 1))
#define Task_FinalizeSaleToShop_BerryPouch ((TaskFunc) (0x813E7F0 | 1))

#define SHOPKEEPER_COLOUR_CODE_LENGTH 5

//Vanilla prints the shopkeeper's own lines in black. The shop asks ContextNpcGetTextColor when it opens too, but
//only uses the answer to pick the male or female font. Writes the colour code script messages use (0x80F6D78)
//and returns its length; nothing for black
static u32 WriteShopkeeperColourCode(u8* dest)
{
	u8 npcColour = ContextNpcGetTextColor();

	if (npcColour != 0 && npcColour != 1) //Blue, red
		return 0;

	dest[0] = 0xFC; //Text colour, highlight and shadow
	dest[1] = 0x04;
	dest[2] = (npcColour == 0) ? TEXT_COLOR_BLUE : TEXT_COLOR_RED;
	dest[3] = TEXT_COLOR_WHITE;
	dest[4] = TEXT_COLOR_LIGHT_GREY;
	return SHOPKEEPER_COLOUR_CODE_LENGTH;
}

//Replaces Task_ReturnToShopMenu (0x809AD8C), which prints "Is there anything else I can do?" in the field
void Task_ReturnToShopMenuInNpcColour(u8 taskId)
{
	u8* text = gStringVar4;

	if (!IsWeatherNotFadingIn())
		return;

	text += WriteShopkeeperColourCode(text);
	StringExpandPlaceholders(text, gText_AnythingElseICanHelp);
	DisplayItemMessageOnField(taskId, GetMartFontId(), gStringVar4, ShowShopMenuAfterExitingBuyOrSellMenu); //Not expanded again when given gStringVar4
}

//The buy screen, and the bag, TM Case or Berry Pouch opened to sell. Every message there but the sale itself is the
//shopkeeper's. The opened-from values outlive the screens, so the screen has to be the one running
static bool8 IsShopkeeperSpeaking(TaskFunc nextTask)
{
	MainCallback screen = gMain.callback2;

	if (nextTask == Task_FinalizeSaleToShop
	|| nextTask == Task_FinalizeSaleToShop_TMCase
	|| nextTask == Task_FinalizeSaleToShop_BerryPouch)
		return FALSE;

	return screen == CB2_BuyMenu
		|| (screen == CB2_BagMenuRun && gBagMenuState.location == BAG_OPEN_SELL_ITEM)
		|| (screen == CB2_TMCaseIdle && sTMCaseOpenedFrom == OPENED_TO_SELL)
		|| (screen == CB2_BerryPouchIdle && sBerryPouchOpenedFrom == OPENED_TO_SELL);
}

//Called by DisplayMessageAndContinueTask (hook at 0x80BF4A8) in place of its own expansion into gStringVar4, which
//the buy screen, the bag, the TM Case and the Berry Pouch all print their messages through
u8* ExpandTaskMessageInShopkeeperColour(const u8* string, TaskFunc nextTask)
{
	u8 colourCode[SHOPKEEPER_COLOUR_CODE_LENGTH];
	u32 codeLength, i;

	codeLength = IsShopkeeperSpeaking(nextTask) ? WriteShopkeeperColourCode(colourCode) : 0;

	if (string != gStringVar4)
		StringExpandPlaceholders(gStringVar4 + codeLength, string);
	else if (codeLength != 0)
	{
		//Already expanded by the caller, so make room in place
		for (i = StringLength(gStringVar4) + 1; i-- > 0;)
			gStringVar4[i + codeLength] = gStringVar4[i];
	}

	for (i = 0; i < codeLength; ++i)
		gStringVar4[i] = colourCode[i];

	return gStringVar4;
}

// Premier Ball Bonus
#define tItemCount data[1]
#define tItemId data[5]
void Task_ReturnToItemListAfterItemPurchase(u8 taskId)
{
	s16* data = gTasks[taskId].data;

	if (gMain.newKeys & (A_BUTTON | B_BUTTON))
	{
		PlaySE(SE_SELECT);
		if (GetPocketByItemId(tItemId) == POCKET_POKE_BALLS)
		{
			#ifdef MULTIPLE_PREMIER_BALLS_AT_ONCE
			u8 nPremier = tItemCount / 10;
			#else
			u8 nPremier = 1;
			#endif
			if (nPremier > 0 && AddBagItem(ITEM_PREMIER_BALL, nPremier))
			{
				ConvertIntToDecimalStringN(gStringVar1, nPremier, 2, 1);
				StringCopy(gStringVar2, ItemId_GetName(ITEM_PREMIER_BALL));

				if (nPremier == 1)
					BuyMenuDisplayMessage(taskId, gText_ThrowInOnePremierBall, BuyMenuReturnToItemList);
				else
					BuyMenuDisplayMessage(taskId, gText_ThrowInPremierBalls, BuyMenuReturnToItemList);
			}
			else
			{
				BuyMenuReturnToItemList(taskId);
			}
		}
		else
		{
			BuyMenuReturnToItemList(taskId);
		}
	}
}

#define tItemCount data[1]
#define tListTaskId data[7]
void Task_ReturnToSellListAfterTmPurchase(u8 taskId)
{
	s16 *data = gTasks[taskId].data;

	if (gMain.newKeys & (A_BUTTON | B_BUTTON))
	{
		IncrementGameStat(GAME_STAT_SHOPPED);
		RemoveMoney(&gSaveBlock1->money, gShopData.itemPrice);
		PlaySE(SE_MONEY);
		PrintMoneyAmountInMoneyBox(0, GetMoney(&gSaveBlock1->money), 0);
		RedrawListMenu(tListTaskId);
		BuyMenuReturnToItemList(taskId);
	}
}

void ReloadMartListForTmPurchase(u8 taskId)
{	
	#ifdef REUSABLE_TMS
	s16 *data = gTasks[taskId].data;

	if (GetPocketByItemId(tItemId) == POCKET_TM_CASE)
		BuyMenuDisplayMessage(taskId, (void*) 0x84167E7, Task_ReturnToSellListAfterTmPurchase);
	else
	#endif
		BuyMenuDisplayMessage(taskId, (void*) 0x84167E7, (TaskFunc) (0x809BF0C | 1)); //BuyMenuSubtractMoney
}
#undef tItemId

//Multiple Registered Items////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool8 IsItemRegistered(u16 item)
{
	u32 i;

	for (i = 0; i < REGISTERED_ITEM_COUNT; ++i)
	{
		if (gSaveBlock1->registeredItems[i] == item)
			return TRUE;
	}

	return FALSE;
}

bool8 CanRegisterNewItem(void)
{
	u32 i;

	for (i = 0; i < REGISTERED_ITEM_COUNT; ++i)
	{
		if (gSaveBlock1->registeredItems[i] == ITEM_NONE)
			return TRUE;
	}

	return FALSE;
}

void RegisterItem(u16 item)
{
	u32 i;

	for (i = 0; i < REGISTERED_ITEM_COUNT; ++i)
	{
		if (gSaveBlock1->registeredItems[i] == ITEM_NONE)
		{
			gSaveBlock1->registeredItems[i] = item;
			break;
		}
	}
}

void RemoveRegisteredItem(u16 item)
{
	u32 i;

	for (i = 0; i < REGISTERED_ITEM_COUNT; ++i)
	{
		if (gSaveBlock1->registeredItems[i] == item)
		{
			gSaveBlock1->registeredItems[i] = ITEM_NONE;
			CompactRegisteredItems();
			break;
		}
	}
}

void CompactRegisteredItems(void)
{
	u32 i, j;
 
	//Bubble sort because it doesn't need to be quick
	for (i = 0; i < REGISTERED_ITEM_COUNT - 1; ++i)       
	{
	   // Last i elements are already in place    
		for (j = 0; j < REGISTERED_ITEM_COUNT - i - 1; ++j)
		{
			if (gSaveBlock1->registeredItems[j] == ITEM_NONE && gSaveBlock1->registeredItems[j + 1] != ITEM_NONE)
			{
				u16 temp = gSaveBlock1->registeredItems[j + 1];
				gSaveBlock1->registeredItems[j + 1] = gSaveBlock1->registeredItems[j];
				gSaveBlock1->registeredItems[j] = temp;
			}
		}
	}
}

void HandleItemRegistration(u16 item)
{
	if (IsItemRegistered(item))
		RemoveRegisteredItem(item); //Toggle off
	else
	{
		if (!CanRegisterNewItem())
			RemoveRegisteredItem(gSaveBlock1->registeredItems[0]); //Remove the oldest item to make room for a new one

		RegisterItem(item);
	}
}

//Bag Expansion////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define sBagRegularItems ((struct ItemSlot*) 0x203BB20)
#define sBagKeyItems (sBagRegularItems + NUM_REGULAR_ITEMS)
#define sBagPokeBalls (sBagKeyItems + NUM_KEY_ITEMS)
#define sBagTMHM (sBagPokeBalls + NUM_POKE_BALLS)
#define sBagBerries (sBagTMHM + NUM_TMSHMS)

#define sBagItemAmounts ((u16*) 0x203C74A)

#define NUM_REGULAR_ITEMS 450
#define NUM_KEY_ITEMS 75
#define NUM_POKE_BALLS 50
#define NUM_BERRIES 75

#define LARGEST_POCKET_NUM NUM_REGULAR_ITEMS
#define TOTAL_POSSIBLE_BAG_ITEMS (450 + 75 + 50 + 75 + 128) //Do not change this line!

//Throw an error if the player tried to add too many items.
#if (NUM_REGULAR_ITEMS + NUM_KEY_ITEMS + NUM_POKE_BALLS + NUM_BERRIES + NUM_TMSHMS) > TOTAL_POSSIBLE_BAG_ITEMS
#error "The total number of bag items has exceeded 650! Please reduce the possible number of items in the bag."
#endif

//New Game Plus copies over all bag contents except key items.
_Static_assert(NUM_REGULAR_ITEMS == NGP_BAG_ITEMS_COUNT, "NGP_BAG_ITEMS_COUNT is stale");
_Static_assert(NUM_POKE_BALLS == NGP_BAG_BALLS_COUNT, "NGP_BAG_BALLS_COUNT is stale");
_Static_assert(NUM_BERRIES == NGP_BAG_BERRIES_COUNT, "NGP_BAG_BERRIES_COUNT is stale");
_Static_assert(NUM_TMS + NUM_HMS == NGP_TMHM_COUNT, "NGP_TMHM_COUNT is stale");

struct BagSlots
{
	struct ItemSlot bagPocket_Items[NUM_REGULAR_ITEMS];
	struct ItemSlot bagPocket_KeyItems[NUM_KEY_ITEMS];
	struct ItemSlot bagPocket_PokeBalls[NUM_POKE_BALLS];
	u16 itemsAbove[3];
	u16 cursorPos[3];
	u16 registeredItems[NELEMS(gSaveBlock1->registeredItems)];
	u16 pocket;
	struct BagViewState viewState;
};

const struct BagPockets sBagPocketArrangement =
{
	.itemRam = sBagRegularItems,
	.itemAmount = NUM_REGULAR_ITEMS,
	.keyItemRam = sBagKeyItems,
	.keyItemAmount = NUM_KEY_ITEMS,
	.pokeBallRam = sBagPokeBalls,
	.pokeBallAmount = NUM_POKE_BALLS,
	.tmRam = sBagTMHM,
	.tmAmount = NUM_TMSHMS,
	.berryRam = sBagBerries,
	.berryAmount = NUM_BERRIES,
};

void SetMemoryForBagStorage(void)
{
	*gBagPockets = sBagPocketArrangement;
}

//Bag Pockets
//Vanilla Fire Red only has 3 bags, so we use some filtering magic to have items in the Items pocket
//get split into new pockets. The bag view state is stored in the save block, so it persists across saves.
//The old man and pokedude tutorials still use a 3-pocket bag for their tutorials.

#define BAG_VIEW_STATE_MAGIC 0x56474145 //Changed whenever the layout of gBagViewState or the flags moves

_Static_assert(ITEMS_COUNT <= BAG_FREE_SPACE_FLAGS_SIZE * 8, "gBagFreeSpaceFlags is too small for ITEMS_COUNT");
_Static_assert(sizeof(struct BagViewState) <= 0x50, "gBagViewState overlaps gBagFreeSpaceFlags in BPRE.ld");

#define tBagListTaskId data[0]
#define tSwitchDir data[11]

#define SetBagVisualPocketId ((void (*)(u8)) (0x8098528 | 1))
#define CreatePocketScrollArrowPair ((void (*)(void)) (0x8108888 | 1))
#define PrintBagPocketNameText ((void (*)(const u8*)) (0x810B958 | 1))
#define MoveItemSlotInList ((void (*)(struct ItemSlot*, u32, u32)) (0x8108D60 | 1))
#define AddPocketSwitchArrowPair ((u8 (*)(const struct ScrollArrowsTemplate*, u16*)) (0x8133A20 | 1))
#define sVanillaPocketNames ((const u8* const*) 0x8452CFC)
#define sVanillaPocketSwitchArrowsTemplate ((const struct ScrollArrowsTemplate*) 0x8452F6C)
#define sBagWindowTemplates ((const struct WindowTemplate*) 0x8453104)
#define sBagWindowIds ((u8*) 0x203AD34)

extern const u8 gText_BagPocket_Items[];
extern const u8 gText_BagPocket_Medicine[];
extern const u8 gText_BagPocket_HeldItems[];
extern const u8 gText_BagPocket_MegaStones[];
extern const u8 gText_BagPocket_KeyItems[];
extern const u8 gText_BagPocket_PokeBalls[];
extern const u8 gText_BagPocket_ZCrystals[];
extern const u8 gText_BagPocket_Sellables[];
extern const u8 gText_BagPocket_FreeSpace[];
extern const u8 gText_MovedToFreeSpace[];
extern const u8 gText_ObtainPocket_Items[];
extern const u8 gText_ObtainPocket_Medicine[];
extern const u8 gText_ObtainPocket_HeldItems[];
extern const u8 gText_ObtainPocket_MegaStones[];
extern const u8 gText_ObtainPocket_ZCrystals[];
extern const u8 gText_ObtainPocket_Sellables[];
extern const u8 gText_ObtainPocket_FreeSpace[];
extern const u8 gText_ReceivedItemFromMonToPocket[];
extern const u8 gText_SwitchedHeldItemToPocket[];
extern const u8 gText_MovedOutOfFreeSpace[];

static const u8 sBagViewRomPockets[BAG_VIEW_COUNT] =
{
	[BAG_VIEW_MEDICINE] = POCKET_ITEMS - 1,
	[BAG_VIEW_ITEMS] = POCKET_ITEMS - 1,
	[BAG_VIEW_HELD_ITEMS] = POCKET_ITEMS - 1,
	[BAG_VIEW_MEGA_STONES] = POCKET_ITEMS - 1,
	[BAG_VIEW_KEY_ITEMS] = POCKET_KEY_ITEMS - 1,
	[BAG_VIEW_POKE_BALLS] = POCKET_POKE_BALLS - 1,
	[BAG_VIEW_Z_CRYSTALS] = POCKET_ITEMS - 1,
	[BAG_VIEW_SELLABLES] = POCKET_ITEMS - 1,
	[BAG_VIEW_FREE_SPACE] = POCKET_ITEMS - 1,
};

static const u8 sDefaultBagViewForRomPocket[MAIN_POCKETS_COUNT] =
{
	BAG_VIEW_ITEMS,
	BAG_VIEW_KEY_ITEMS,
	BAG_VIEW_POKE_BALLS,
};

static const u8* const sBagViewNames[BAG_VIEW_COUNT] =
{
	[BAG_VIEW_MEDICINE] = gText_BagPocket_Medicine,
	[BAG_VIEW_ITEMS] = gText_BagPocket_Items,
	[BAG_VIEW_HELD_ITEMS] = gText_BagPocket_HeldItems,
	[BAG_VIEW_MEGA_STONES] = gText_BagPocket_MegaStones,
	[BAG_VIEW_KEY_ITEMS] = gText_BagPocket_KeyItems,
	[BAG_VIEW_POKE_BALLS] = gText_BagPocket_PokeBalls,
	[BAG_VIEW_Z_CRYSTALS] = gText_BagPocket_ZCrystals,
	[BAG_VIEW_SELLABLES] = gText_BagPocket_Sellables,
	[BAG_VIEW_FREE_SPACE] = gText_BagPocket_FreeSpace,
};

static const struct ScrollArrowsTemplate sBagViewSwitchArrowsTemplate =
{
	.firstArrowType = SCROLL_ARROW_LEFT,
	.firstX = 8,
	.firstY = 72,
	.secondArrowType = SCROLL_ARROW_RIGHT,
	.secondX = 72,
	.secondY = 72,
	.fullyUpThreshold = 0xFFFF, //The pockets wrap around, so neither arrow ever hides
	.fullyDownThreshold = 0xFFFF,
	.tileTag = 111,
	.palTag = 111,
	.palNum = 0,
};

//One dot per pocket in the gap between the pocket name box and the bag picture
#define BAG_VIEW_DOTS_TAG 0x4B50
#define BAG_VIEW_DOTS_CENTRE_X 44
#define BAG_VIEW_DOTS_Y 30
#define tDotView data[0]

static const u8 sBagViewDotsGfx[2 * TILE_SIZE_4BPP] __attribute__((aligned(4))) =
{
	//Other pockets
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
	0x00, 0x20, 0x02, 0x00,  0x00, 0x22, 0x22, 0x00,
	0x00, 0x22, 0x22, 0x00,  0x00, 0x20, 0x02, 0x00,
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
	//The open pocket
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
	0x00, 0x10, 0x01, 0x00,  0x00, 0x11, 0x11, 0x00,
	0x00, 0x11, 0x11, 0x00,  0x00, 0x10, 0x01, 0x00,
	0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00,
};

//The pocket name box's own fill and the list's background colour
static const u16 sBagViewDotsPal[16] = {0x0000, 0x7F56, 0x1C60};

static const struct SpriteSheet sBagViewDotsSheet = {sBagViewDotsGfx, sizeof(sBagViewDotsGfx), BAG_VIEW_DOTS_TAG};
static const struct SpritePalette sBagViewDotsPalette = {sBagViewDotsPal, BAG_VIEW_DOTS_TAG};

static const struct OamData sBagViewDotOam =
{
	.shape = SPRITE_SHAPE(8x8),
	.size = SPRITE_SIZE(8x8),
	.priority = 1,
};

static void SpriteCB_BagViewDot(struct Sprite* sprite);
static const struct SpriteTemplate sBagViewDotTemplate =
{
	.tileTag = BAG_VIEW_DOTS_TAG,
	.paletteTag = BAG_VIEW_DOTS_TAG,
	.oam = &sBagViewDotOam,
	.anims = gDummySpriteAnimTable,
	.images = NULL,
	.affineAnims = gDummySpriteAffineAnimTable,
	.callback = SpriteCB_BagViewDot,
};

//The ROM's context menu windows stop at four rows. This one takes the vanilla context menu's tiles plus
//the yes/no and quantity windows' after them: every option closes the menu before those open, and
//nothing past tile 0x3FF is addressable. It is wider so "Free Space" fits, which would put its frame
//over the "X is selected." box.
static const struct WindowTemplate sFiveRowContextMenuTemplate __attribute__((aligned(4))) =
{
	.bg = 0,
	.tilemapLeft = 20,
	.tilemapTop = 9,
	.width = 9,
	.height = 10,
	.paletteNum = 15,
	.baseBlock = 0x20A,
};

//So the "X is selected." box is narrowed beside it. "<item name> is" still fits on its line.
static const struct WindowTemplate sNarrowItemSelectedTemplate __attribute__((aligned(4))) =
{
	.bg = 0,
	.tilemapLeft = 6,
	.tilemapTop = 15,
	.width = 12,
	.height = 4,
	.paletteNum = 12,
	.baseBlock = 0x2A2,
};

static bool8 BagUsesViews(void)
{
	return gBagMenuState.location < BAG_OPEN_OLD_MAN
		|| gBagMenuState.location > BAG_OPEN_POKE_DUDE_TM_CASE;
}

static void ValidateBagViewState(void)
{
	if (gBagViewState.magic != BAG_VIEW_STATE_MAGIC)
	{
		Memset(&gBagViewState, 0, sizeof(gBagViewState));
		Memset(gBagFreeSpaceFlags, 0, BAG_FREE_SPACE_FLAGS_SIZE);
		gBagViewState.magic = BAG_VIEW_STATE_MAGIC;
	}

	if (gBagViewState.view >= BAG_VIEW_COUNT)
		gBagViewState.view = BAG_VIEW_ITEMS;
}

bool8 IsItemInFreeSpace(u16 item)
{
	item = SanitizeItemId(item);
	return gBagViewState.magic == BAG_VIEW_STATE_MAGIC
		&& (gBagFreeSpaceFlags[item / 8] & (1 << (item % 8))) != 0;
}

static bool8 IsMedicine(u16 item)
{
	u8 type = gItemsByType[SanitizeItemId(item)];

	return item == ITEM_BERRY_JUICE //Typed as a held item, but later games file it under Medicine
		|| item == ITEM_ODD_KEYSTONE //Zeromin in Amethyst: resets EVs
		|| (type >= ITEM_TYPE_FULL_RESTORE && type <= ITEM_TYPE_PP_RECOVERY)
		|| (type >= ITEM_TYPE_LEVEL_MODIFIER && type <= ITEM_TYPE_SPEED_WING);
}

static bool8 IsHeldItem(u16 item)
{
	switch (gItemsByType[SanitizeItemId(item)])
	{
		case ITEM_TYPE_STAT_BOOST_HELD_ITEM:
		case ITEM_TYPE_HELD_ITEM:
		case ITEM_TYPE_INCENSE:
		case ITEM_TYPE_GEM:
		case ITEM_TYPE_PLATE:
		case ITEM_TYPE_MEMORY:
		case ITEM_TYPE_DRIVE:
			return TRUE;
	}

	//Evolution items that also do something when held. Dragon Scale and Up-Grade have hold effects, but
	//nothing in battle reads them.
	switch (item)
	{
		case ITEM_KINGS_ROCK:
		case ITEM_RAZOR_FANG:
		case ITEM_RAZOR_CLAW:
		case ITEM_METAL_COAT:
		case ITEM_DEEP_SEA_TOOTH:
		case ITEM_DEEP_SEA_SCALE:
		case ITEM_EVERSTONE:
			return TRUE;
		default:
			return FALSE;
	}
}

#define ItemUseOutOfBattle_CannotUse ((ItemUseFunc) (0x80A2238 | 1))

static bool8 IsSellable(u16 item)
{
	//Amethyst reuses some sellable slots for usable items (eg. Wishing Piece is the ShimmerStone)
	if (ItemId_GetFieldFunc(item) != ItemUseOutOfBattle_CannotUse)
		return FALSE;

	switch (item)
	{
		case ITEM_BOTTLE_CAP: //Spent on Hyper Training in Tsarvosa
		case ITEM_GOLD_BOTTLE_CAP:
			return FALSE;
	}

	switch (gItemsByType[SanitizeItemId(item)])
	{
		case ITEM_TYPE_SELLABLE:
		case ITEM_TYPE_RELIC:
		case ITEM_TYPE_SHARD:
			return TRUE;
		default:
			return FALSE;
	}
}

static u8 GetItemsPocketView(u16 item)
{
	if (IsItemInFreeSpace(item))
		return BAG_VIEW_FREE_SPACE;
	if (gItemsByType[SanitizeItemId(item)] == ITEM_TYPE_Z_CRYSTAL) // Before mega stones: Ultranecrozium Z is both
		return BAG_VIEW_Z_CRYSTALS;
	if (IsMegaStone(item) || gItemsByType[SanitizeItemId(item)] == ITEM_TYPE_PRIMAL_ORB)
		return BAG_VIEW_MEGA_STONES;
	if (IsMedicine(item))
		return BAG_VIEW_MEDICINE;
	if (IsHeldItem(item))
		return BAG_VIEW_HELD_ITEMS;
	if (IsSellable(item))
		return BAG_VIEW_SELLABLES;

	return BAG_VIEW_ITEMS;
}

static bool8 IsItemsPocketView(u8 view)
{
	return sBagViewRomPockets[view] == POCKET_ITEMS - 1;
}

//Returns BAG_VIEW_COUNT when the Items pocket is shown whole
static u8 GetShownItemsPocketView(void)
{
	if (!BagUsesViews())
		return BAG_VIEW_COUNT;

	if (gBagViewState.view < BAG_VIEW_COUNT && IsItemsPocketView(gBagViewState.view))
		return gBagViewState.view;

	return BAG_VIEW_ITEMS;
}

static u16 GetItemsPocketSliceStart(void)
{
	u8 view = GetShownItemsPocketView();
	return (view < BAG_VIEW_COUNT) ? gBagViewState.sliceStart[view] : 0;
}

static s8 CompareItemsByBagView(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	u8 view1 = (itemSlot1->itemId == ITEM_NONE) ? 0xFF : GetItemsPocketView(itemSlot1->itemId);
	u8 view2 = (itemSlot2->itemId == ITEM_NONE) ? 0xFF : GetItemsPocketView(itemSlot2->itemId);

	if (view1 < view2)
		return -1;
	else if (view1 > view2)
		return 1;

	return 0;
}

//MergeSort is stable, so each pocket keeps the player's own order. Expects empty slots at the back.
static void GroupItemsPocketByView(void)
{
	u32 count;

	ValidateBagViewState();
	for (count = 0; count < NUM_REGULAR_ITEMS && sBagRegularItems[count].itemId != ITEM_NONE; ++count);

	if (count > 1)
		MergeSort(sBagRegularItems, 0, count - 1, CompareItemsByBagView);
}

//Free Space marks are per item and stay until the player chooses Put Back, even while none of the item
//is in the bag: a held item given to a Pokemon comes back to Free Space.
static void ComputeItemsPocketSlices(void)
{
	u32 i;

	for (i = 0; i < BAG_VIEW_COUNT; ++i)
	{
		gBagViewState.sliceStart[i] = 0;
		gBagViewState.sliceCount[i] = 0;
	}

	for (i = 0; i < NUM_REGULAR_ITEMS && sBagRegularItems[i].itemId != ITEM_NONE; ++i)
	{
		u8 view = GetItemsPocketView(sBagRegularItems[i].itemId);

		if (gBagViewState.sliceCount[view]++ == 0)
			gBagViewState.sliceStart[view] = i;
	}
}

static void SaveBagViewCursor(void)
{
	u8 view = gBagViewState.view;
	u8 pocket = sBagViewRomPockets[view];

	gBagViewState.cursorPos[view] = gBagMenuState.cursorPos[pocket];
	gBagViewState.itemsAbove[view] = gBagMenuState.itemsAbove[pocket];
}

static void LoadBagViewCursor(void)
{
	u8 view = gBagViewState.view;
	u8 pocket = sBagViewRomPockets[view];

	gBagMenuState.cursorPos[pocket] = gBagViewState.cursorPos[view];
	gBagMenuState.itemsAbove[pocket] = gBagViewState.itemsAbove[view];
}

//The bag can be opened straight to a real pocket (eg. the Poke Balls pocket in battle)
static void SyncBagViewToRomPocket(void)
{
	if (BagUsesViews()
	&& gBagMenuState.pocket < MAIN_POCKETS_COUNT
	&& sBagViewRomPockets[gBagViewState.view] != gBagMenuState.pocket)
	{
		SaveBagViewCursor();
		gBagViewState.view = sDefaultBagViewForRomPocket[gBagMenuState.pocket];
		LoadBagViewCursor();
	}
}

static void UpdateBagMenuPocketCounts(u8 pocket)
{
	u16 count = GetNumItemsInPocket(pocket);

	if (sBagMenuDisplay == NULL)
		return;

	sBagMenuDisplay->nItems[pocket] = count;
	sBagMenuDisplay->maxShowed[pocket] = (count + 1 > 6) ? 6 : count + 1;
}

//The ROM's version recounted GetPocketByItemId's 1-based pocket, so using an Items item refreshed Key Items
void RemoveUsedItem(void)
{
	u8 pocket = GetPocketByItemId(Var800E) - 1;

	RemoveBagItem(Var800E, 1);
	if (pocket < MAIN_POCKETS_COUNT)
	{
		CountItemsInBag(pocket);
		PocketCalculateInitialCursorPosAndItemsAbove(pocket);
	}

	CopyItemName(Var800E, gStringVar2);
	StringExpandPlaceholders(gStringVar4, gText_PlayerUsedVar2);
}

void CountItemsInBag(u8 pocket)
{
	if (pocket >= MAIN_POCKETS_COUNT)
		return;

	ValidateBagViewState();

	switch (pocket) {
		case 0:
			CompactItemsInBagPocket(sBagPocketArrangement.itemRam, sBagPocketArrangement.itemAmount);
			break;
		case 1:
			CompactItemsInBagPocket(sBagPocketArrangement.keyItemRam, sBagPocketArrangement.keyItemAmount);
			break;
		default:
			CompactItemsInBagPocket(sBagPocketArrangement.pokeBallRam, sBagPocketArrangement.pokeBallAmount);
			break;
	}

	StoreBagItemCount();
	if (pocket == POCKET_ITEMS - 1)
		ComputeItemsPocketSlices();
	if (pocket == gBagMenuState.pocket)
		SyncBagViewToRomPocket();

	UpdateBagMenuPocketCounts(pocket);
}

bool8 ScrCmd_checkitemtype(struct ScriptContext* ctx)
{
	u16 item = VarGet(ScriptReadHalfword(ctx));

	gBagViewState.lastPocketCheckedItem = item;
	gSpecialVar_LastResult = GetPocketByItemId(item);
	return FALSE;
}

//The ROM's obtain and find scripts run checkitemtype on the item, then switch on the pocket, which
//overwrites Var8000; this is the Items pocket case.
//The ROM's own names for the other pockets, eg. "Key Items Pocket"
#define sStdStrings ((const u8* const*) 0x83E06B8)
#define STDSTRING_ITEMS_POCKET 0x18

static const u8* GetPocketNameForItemMessage(u16 item)
{
	u8 pocket = GetPocketByItemId(item);

	if (pocket > POCKET_ITEMS && pocket <= POCKET_BERRY_POUCH)
		return sStdStrings[STDSTRING_ITEMS_POCKET + pocket - POCKET_ITEMS];

	switch (GetItemsPocketView(item))
	{
		case BAG_VIEW_MEDICINE:
			return gText_ObtainPocket_Medicine;
		case BAG_VIEW_HELD_ITEMS:
			return gText_ObtainPocket_HeldItems;
		case BAG_VIEW_MEGA_STONES:
			return gText_ObtainPocket_MegaStones;
		case BAG_VIEW_Z_CRYSTALS:
			return gText_ObtainPocket_ZCrystals;
		case BAG_VIEW_SELLABLES:
			return gText_ObtainPocket_Sellables;
		case BAG_VIEW_FREE_SPACE:
			return gText_ObtainPocket_FreeSpace;
		default:
			return gText_ObtainPocket_Items;
	}
}

void BufferObtainedItemPocketName(void)
{
	StringCopy(gStringVar3, GetPocketNameForItemMessage(gBagViewState.lastPocketCheckedItem));
}

#define ItemUse_SetQuestLogEvent ((void (*)(u8, struct Pokemon*, u16, u16)) (0x80A2294 | 1))
#define RecordHeldItemSwitch ((void (*)(struct Pokemon*, u16, u16)) (0x8124B60 | 1))
#define QL_EVENT_TOOK_HELD_ITEM 8

//Party menu "Take"
void DisplayTakeHeldItemMessage(struct Pokemon* mon, u16 item, bool8 keepOpen)
{
	ItemUse_SetQuestLogEvent(QL_EVENT_TOOK_HELD_ITEM, mon, item, 0xFFFF);
	GetMonNickname(mon, gStringVar1);
	CopyItemName(item, gStringVar2);
	StringCopy(gStringVar3, GetPocketNameForItemMessage(item));
	StringExpandPlaceholders(gStringVar4, gText_ReceivedItemFromMonToPocket);
	DisplayPartyMenuMessage(gStringVar4, keepOpen);
	ScheduleBgCopyTilemapToVram(2);
}

//Giving an item to a Pokemon that already holds one; the old one goes in the bag
void DisplaySwitchedHeldItemMessage(u16 newItem, u16 oldItem, bool8 keepOpen)
{
	RecordHeldItemSwitch(&gPlayerParty[gPartyMenu.slotId], oldItem, newItem);
	CopyItemName(newItem, gStringVar1);
	CopyItemName(oldItem, gStringVar2);
	StringCopy(gStringVar3, GetPocketNameForItemMessage(oldItem));
	StringExpandPlaceholders(gStringVar4, gText_SwitchedHeldItemToPocket);
	DisplayPartyMenuMessage(gStringVar4, keepOpen);
	ScheduleBgCopyTilemapToVram(2);
}

#undef sStdStrings
#undef ItemUse_SetQuestLogEvent
#undef RecordHeldItemSwitch

void ResetBagCursorPositions(void)
{
	u32 i;

	gBagMenuState.pocket = POCKET_ITEMS - 1;
	gBagMenuState.bagOpen = FALSE;
	for (i = 0; i < MAIN_POCKETS_COUNT; ++i)
	{
		gBagMenuState.itemsAbove[i] = 0;
		gBagMenuState.cursorPos[i] = 0;
	}

	ValidateBagViewState();
	gBagViewState.view = BAG_VIEW_ITEMS;
	for (i = 0; i < BAG_VIEW_COUNT; ++i)
	{
		gBagViewState.cursorPos[i] = 0;
		gBagViewState.itemsAbove[i] = 0;
	}
}

u16 BagGetItemIdByPocketPosition(u8 pocketId, u16 pos)
{
	struct ItemSlot* itemSlots = ((struct BagPocket*) gBagPockets)[pocketId - 1].itemSlots;

	if (pocketId == POCKET_ITEMS)
		pos += GetItemsPocketSliceStart();

	return itemSlots[pos].itemId;
}

u16 BagGetQuantityByPocketPosition(u8 pocketId, u16 pos)
{
	struct ItemSlot* itemSlots = ((struct BagPocket*) gBagPockets)[pocketId - 1].itemSlots;

	if (pocketId == POCKET_ITEMS)
		pos += GetItemsPocketSliceStart();

	return GetBagItemQuantity(&itemSlots[pos].quantity);
}

void BagMoveItemInPocket(u16 from, u16 to)
{
	struct ItemSlot* itemSlots = ((struct BagPocket*) gBagPockets)[gBagMenuState.pocket].itemSlots;

	if (gBagMenuState.pocket == POCKET_ITEMS - 1)
		itemSlots += GetItemsPocketSliceStart();

	MoveItemSlotInList(itemSlots, from, to);
}

void BagPrintPocketName(void)
{
	const u8* name;

	if (BagUsesViews())
		name = sBagViewNames[gBagViewState.view];
	else
		name = sVanillaPocketNames[gBagMenuState.pocket];

	FillWindowPixelBuffer(2, PIXEL_FILL(0));
	PrintBagPocketNameText(name);
}

static void SpriteCB_BagViewDot(struct Sprite* sprite)
{
	sprite->oam.tileNum = sprite->sheetTileStart + (sprite->tDotView == gBagViewState.view);
}

//The bag screen resets the sprites whenever it opens, so a loaded sheet means the dots are up
static void CreateBagViewDots(void)
{
	u32 i;

	if (GetSpriteTileStartByTag(BAG_VIEW_DOTS_TAG) != 0xFFFF)
		return;

	LoadSpriteSheet(&sBagViewDotsSheet);
	LoadSpritePalette(&sBagViewDotsPalette);
	for (i = 0; i < BAG_VIEW_COUNT; ++i)
	{
		u8 spriteId = CreateSprite(&sBagViewDotTemplate, BAG_VIEW_DOTS_CENTRE_X + (i * 2 + 1 - BAG_VIEW_COUNT) * 4, BAG_VIEW_DOTS_Y, 0);

		if (spriteId < MAX_SPRITES)
			gSprites[spriteId].tDotView = i;
	}
}

void CreatePocketSwitchArrowPair(void)
{
	if (sBagMenuDisplay->pocketSwitchMode != 1)
	{
		if (BagUsesViews())
		{
			sBagMenuDisplay->pocketSwitchArrowsTask = AddPocketSwitchArrowPair(&sBagViewSwitchArrowsTemplate, &gBagViewState.view);
			CreateBagViewDots();
		}
		else
			sBagMenuDisplay->pocketSwitchArrowsTask = AddPocketSwitchArrowPair(sVanillaPocketSwitchArrowsTemplate, &gBagMenuState.pocket);
	}
}

//The views wrap around; the demos script the vanilla pockets, which stop at the ends
static bool8 CanSwitchBagPocketFrom(u16 position, bool8 right)
{
	if (BagUsesViews())
		return TRUE;

	return right ? position < MAIN_POCKETS_COUNT - 1 : position > 0;
}

static bool8 CanSwitchBagPocket(bool8 right)
{
	return CanSwitchBagPocketFrom(gBagMenuState.pocket, right);
}

//pocket is where the vanilla demos are heading
u8 ProcessPocketSwitchInput(unusedArg u8 taskId, u8 pocket)
{
	if (sBagMenuDisplay->pocketSwitchMode != 0)
		return 0;

	//L/R belong to the list, which pages through long pockets with them
	if (JOY_NEW(DPAD_LEFT))
	{
		if (!CanSwitchBagPocketFrom(pocket, FALSE))
			return 0;

		PlaySE(SE_RG_BAG2);
		return 1;
	}
	else if (JOY_NEW(DPAD_RIGHT))
	{
		if (!CanSwitchBagPocketFrom(pocket, TRUE))
			return 0;

		PlaySE(SE_RG_BAG2);
		return 2;
	}

	return 0;
}

static void Task_AnimateSwitchPockets(u8 taskId)
{
	s16* data = gTasks[taskId].data;
	u8 pocket;

	if (!MenuHelpers_LinkSomething() && BagUsesViews()) //The demos drive their own switches
	{
		switch (ProcessPocketSwitchInput(taskId, gBagMenuState.pocket + tSwitchDir)) {
			case 1:
				SwitchTaskToFollowupFunc(taskId);
				SwitchPockets(taskId, -1, TRUE);
				return;
			case 2:
				SwitchTaskToFollowupFunc(taskId);
				SwitchPockets(taskId, 1, TRUE);
				return;
		}
	}

	//Vanilla idled 12 frames here while it wiped the list row by row; the list is already cleared at once
	if (BagUsesViews())
		gBagMenuState.pocket = sBagViewRomPockets[gBagViewState.view];
	else
		gBagMenuState.pocket += tSwitchDir;

	pocket = gBagMenuState.pocket;
	if (BagUsesViews())
	{
		//Another pocket's items may have been used or moved since this one was last shown
		UpdateBagMenuPocketCounts(pocket);
		PocketCalculateInitialCursorPosAndItemsAbove(pocket);
	}

	BagPrintPocketName();
	Bag_BuildListMenuTemplate(pocket);
	tBagListTaskId = ListMenuInit(gMultiuseListMenuTemplate, gBagMenuState.cursorPos[pocket], gBagMenuState.itemsAbove[pocket]);
	PutWindowTilemap(1);
	PutWindowTilemap(2);
	ScheduleBgCopyTilemapToVram(0);
	CreatePocketScrollArrowPair();
	CreatePocketSwitchArrowPair();
	SwitchTaskToFollowupFunc(taskId);
}

void SwitchPockets(u8 taskId, s16 delta, bool16 skipEraseList)
{
	s16* data = gTasks[taskId].data;
	u8 newPocket;

	tSwitchDir = delta;

	if (!skipEraseList)
	{
		ClearWindowTilemap(0);
		ClearWindowTilemap(1);
		ClearWindowTilemap(2);
		DestroyListMenuTask(tBagListTaskId, &gBagMenuState.cursorPos[gBagMenuState.pocket], &gBagMenuState.itemsAbove[gBagMenuState.pocket]);
		ScheduleBgCopyTilemapToVram(0);
		DestroyItemMenuIcon(sBagMenuDisplay->itemMenuIcon ^ 1);
		BagDestroyPocketScrollArrowPair();
	}

	ScheduleBgCopyTilemapToVram(1);
	sItemDescriptionPocket = 0; //Views can share a ROM pocket, so the pocket number alone misses the switch

	if (BagUsesViews())
	{
		if (!skipEraseList) //Otherwise the list was never rebuilt for the pocket being passed through
			SaveBagViewCursor();

		gBagViewState.view = (gBagViewState.view + BAG_VIEW_COUNT + delta) % BAG_VIEW_COUNT;
		LoadBagViewCursor();
		newPocket = sBagViewRomPockets[gBagViewState.view];
	}
	else
		newPocket = gBagMenuState.pocket + delta;

	SetBagVisualPocketId(newPocket);
	SetTaskFuncWithFollowupFunc(taskId, Task_AnimateSwitchPockets, gTasks[taskId].func);
}

u8 ShowBagWindow(u8 whichWindow, u8 nItems)
{
	u8* windowId = &sBagWindowIds[whichWindow];

	if (*windowId == 0xFF)
	{
		if (whichWindow == 10 && nItems == 4) //Context menu
			*windowId = AddWindow(&sFiveRowContextMenuTemplate);
		else if (whichWindow == 6 && nItems == 0
		&& sBagWindowIds[10] != 0xFF && GetWindowAttribute(sBagWindowIds[10], WINDOW_HEIGHT) == sFiveRowContextMenuTemplate.height)
			*windowId = AddWindow(&sNarrowItemSelectedTemplate);
		else
			*windowId = AddWindow(&sBagWindowTemplates[whichWindow + nItems]);

		if (whichWindow != 6)
			DrawStdFrameWithCustomTileAndPalette(*windowId, FALSE, 0x64, 0xE);
		else
			DrawStdFrameWithCustomTileAndPalette(*windowId, FALSE, 0x81, 0xC);

		ScheduleBgCopyTilemapToVram(0);
	}

	return *windowId;
}

static void ItemMenu_ToggleFreeSpace(u8 taskId)
{
	s16* data = gTasks[taskId].data;
	u16 item = SanitizeItemId(Var800E);
	u8 pocket = gBagMenuState.pocket;

	ValidateBagViewState();
	gBagFreeSpaceFlags[item / 8] ^= 1 << (item % 8);

	HideBagWindow(10);
	HideBagWindow(6);
	PutWindowTilemap(0);
	DestroyListMenuTask(tBagListTaskId, &gBagMenuState.cursorPos[pocket], &gBagMenuState.itemsAbove[pocket]);
	CountItemsInBag(pocket);
	PocketCalculateInitialCursorPosAndItemsAbove(pocket);
	Bag_BuildListMenuTemplate(pocket);
	ForceRedrawItemDescription();
	tBagListTaskId = ListMenuInit(gMultiuseListMenuTemplate, gBagMenuState.cursorPos[pocket], gBagMenuState.itemsAbove[pocket]);

	CopyItemName(item, gStringVar1);
	if (IsItemInFreeSpace(item))
		StringExpandPlaceholders(gStringVar4, gText_MovedToFreeSpace);
	else
	{
		StringCopy(gStringVar2, sBagViewNames[GetItemsPocketView(item)]);
		StringExpandPlaceholders(gStringVar4, gText_MovedOutOfFreeSpace);
	}
	BagPrintTextOnWindow(ShowBagWindow(6, 3), 2, gStringVar4, 0, 2, 1, 0, 0, 1);
	ScheduleBgCopyTilemapToVram(0);
	gTasks[taskId].func = Task_SortFinish; //Waits for A or B, then gives control back to the list
}

#undef tBagListTaskId
#undef tDotView
#undef tSwitchDir

extern void* sBagBgTilemapBuffer;
extern struct ListMenuItem* sBagListMenuItems;
extern u8 (*sBagListMenuItemStrings)[22];

bool8 AllocateBagItemListBuffers(void)
{
	sItemDescriptionPocket = 0; //Reset item description printer

	/*if (sBagBgTilemapBuffer != NULL)
	{
		Free(sBagBgTilemapBuffer);
		sBagBgTilemapBuffer = NULL;
	}*/

	sBagListMenuItems = Malloc((LARGEST_POCKET_NUM + 1) * sizeof(struct ListMenuItem));
	if (sBagListMenuItems == NULL)
		return FALSE;

	sBagListMenuItemStrings = Malloc((LARGEST_POCKET_NUM + 1) * sizeof(*sBagListMenuItemStrings));
	if (sBagListMenuItemStrings == NULL)
		return FALSE;

	return TRUE;
}

extern struct ListMenuItem* sBerryPouchListMenuItems;
bool8 AllocateBerryPouchListBuffers(void)
{
	sBerryPouchListMenuItems = Malloc(NUM_BERRIES * sizeof(struct ListMenuItem));
	if (sBerryPouchListMenuItems == NULL)
		return FALSE;

	return TRUE;
}

#define BagListMenuMoveCursorFunc (void*) (0x081085A4 | 1)
#define BagListMenuItemPrintFunc (void*) (0x8108654 | 1)
#define sListItemTextColor_RegularItem (void*) 0x08452F60
#define gFameCheckerText_Cancel (void*) 0x84161C1
void Bag_BuildListMenuTemplate(u8 pocket)
{
	u32 i, itemCount;
	struct ItemSlot* itemSlots;

	switch (pocket + 1)
	{
		case POCKET_ITEMS:
		default:
			itemSlots = gBagPockets->itemRam + GetItemsPocketSliceStart();
			break;
		case POCKET_KEY_ITEMS:
			itemSlots = gBagPockets->keyItemRam;
			break;
		case POCKET_POKE_BALLS:
			itemSlots = gBagPockets->pokeBallRam;
			break;
	}

	for (i = 0, itemCount = GetNumItemsInPocket(pocket); i < itemCount; ++i)
	{
		BagListMenuGetItemNameColored(sBagListMenuItemStrings[i], itemSlots[i].itemId);
		sBagListMenuItems[i].name = sBagListMenuItemStrings[i];
		sBagListMenuItems[i].id = i;
	}

	StringCopy(sBagListMenuItemStrings[i], sListItemTextColor_RegularItem);
	StringAppend(sBagListMenuItemStrings[i], gFameCheckerText_Cancel);
	sBagListMenuItems[i].name = sBagListMenuItemStrings[i];
	sBagListMenuItems[i].id = i;
	gMultiuseListMenuTemplate->items = sBagListMenuItems;
	gMultiuseListMenuTemplate->totalItems = itemCount + 1;
	gMultiuseListMenuTemplate->windowId = 0;
	gMultiuseListMenuTemplate->header_X = 0;
	gMultiuseListMenuTemplate->item_X = 9;
	gMultiuseListMenuTemplate->cursor_X = 1;
	gMultiuseListMenuTemplate->lettersSpacing = 0;
	gMultiuseListMenuTemplate->itemVerticalPadding = 2;
	gMultiuseListMenuTemplate->upText_Y = 2;
	gMultiuseListMenuTemplate->maxShowed = sBagMenuDisplay->maxShowed[pocket];
	gMultiuseListMenuTemplate->fontId = 2;
	#ifdef UNBOUND
	gMultiuseListMenuTemplate->cursorPal = 1;
	gMultiuseListMenuTemplate->cursorShadowPal = 2;
	#else
	gMultiuseListMenuTemplate->cursorPal = 2;
	gMultiuseListMenuTemplate->cursorShadowPal = 3;
	#endif
	gMultiuseListMenuTemplate->fillValue = 0;
	gMultiuseListMenuTemplate->moveCursorFunc = BagListMenuMoveCursorFunc;
	gMultiuseListMenuTemplate->itemPrintFunc = BagListMenuItemPrintFunc;
	gMultiuseListMenuTemplate->cursorKind = 0;
	gMultiuseListMenuTemplate->scrollMultiple = LIST_MULTIPLE_SCROLL_L_R;
}

void PocketCalculateInitialCursorPosAndItemsAbove(u8 pocketId)
{
	if (gBagMenuState.cursorPos[pocketId] != 0
	&& gBagMenuState.cursorPos[pocketId] + sBagMenuDisplay->maxShowed[pocketId] > GetNumItemsInPocket(pocketId) + 1)
	{
		gBagMenuState.cursorPos[pocketId] = (GetNumItemsInPocket(pocketId) + 1) - sBagMenuDisplay->maxShowed[pocketId];
	}

	if (gBagMenuState.cursorPos[pocketId] + gBagMenuState.itemsAbove[pocketId] >= GetNumItemsInPocket(pocketId) + 1)
	{
		if (GetNumItemsInPocket(pocketId) + 1 < 2)
			gBagMenuState.itemsAbove[pocketId] = 0;
		else
			gBagMenuState.itemsAbove[pocketId] = GetNumItemsInPocket(pocketId);
	}
}

extern struct BagSlots* sBackupPlayerBag;
void BackupPlayerBag(void)
{
	u32 i;

	sBackupPlayerBag = Calloc(sizeof(struct BagSlots));
	Memcpy(sBackupPlayerBag->bagPocket_Items, sBagRegularItems, NUM_REGULAR_ITEMS * sizeof(struct ItemSlot));
	Memcpy(sBackupPlayerBag->bagPocket_KeyItems, sBagKeyItems, NUM_KEY_ITEMS * sizeof(struct ItemSlot));
	Memcpy(sBackupPlayerBag->bagPocket_PokeBalls, sBagPokeBalls, NUM_POKE_BALLS * sizeof(struct ItemSlot));
	Memcpy(sBackupPlayerBag->registeredItems, gSaveBlock1->registeredItems, sizeof(gSaveBlock1->registeredItems));
	sBackupPlayerBag->pocket = gBagMenuState.pocket;
	Memcpy(&sBackupPlayerBag->viewState, &gBagViewState, sizeof(gBagViewState));
	for (i = 0; i < 3; i++)
	{
		sBackupPlayerBag->itemsAbove[i] = gBagMenuState.itemsAbove[i];
		sBackupPlayerBag->cursorPos[i] = gBagMenuState.cursorPos[i];
	}

	Memset(sBagRegularItems, 0, sizeof(struct ItemSlot) * NUM_REGULAR_ITEMS); //Too many to use ClearItemSlots
	ClearItemSlots(sBagKeyItems, NUM_KEY_ITEMS);
	ClearItemSlots(sBagPokeBalls, NUM_POKE_BALLS);
	Memset(gSaveBlock1->registeredItems, 0, sizeof(gSaveBlock1->registeredItems));
	ResetBagCursorPositions();
}

void RestorePlayerBag(void)
{
	u32 i;

	Memcpy(sBagRegularItems, sBackupPlayerBag->bagPocket_Items, NUM_REGULAR_ITEMS * sizeof(struct ItemSlot));
	Memcpy(sBagKeyItems, sBackupPlayerBag->bagPocket_KeyItems, NUM_KEY_ITEMS * sizeof(struct ItemSlot));
	Memcpy(sBagPokeBalls, sBackupPlayerBag->bagPocket_PokeBalls, NUM_POKE_BALLS * sizeof(struct ItemSlot));
	Memcpy(gSaveBlock1->registeredItems, sBackupPlayerBag->registeredItems, sizeof(gSaveBlock1->registeredItems));
	gBagMenuState.pocket = sBackupPlayerBag->pocket;
	Memcpy(&gBagViewState, &sBackupPlayerBag->viewState, sizeof(gBagViewState));
	for (i = 0; i < 3; i++)
	{
		gBagMenuState.cursorPos[i] = sBackupPlayerBag->cursorPos[i];
		gBagMenuState.itemsAbove[i] = sBackupPlayerBag->itemsAbove[i];
	}

	Free(sBackupPlayerBag);
}

#define sPokeDudeItemBackupPtr2 (*((struct ItemSlot***) 0x203B11C))
void PokeDudeBackupKeyItemsTMs(void)
{
	struct ItemSlot* ptr = Calloc((NUM_KEY_ITEMS + sBagPocketArrangement.tmAmount + 1) * sizeof(struct ItemSlot));
	sPokeDudeItemBackupPtr2 = Calloc(0x164);
	*sPokeDudeItemBackupPtr2 = ptr;

	Memcpy(ptr, sBagPocketArrangement.keyItemRam, NUM_KEY_ITEMS * sizeof(struct ItemSlot));
	Memcpy(ptr + NUM_KEY_ITEMS, sBagPocketArrangement.tmRam, sBagPocketArrangement.tmAmount * sizeof(struct ItemSlot));

	Memset(sBagPocketArrangement.keyItemRam, 0, NUM_KEY_ITEMS * sizeof(struct ItemSlot));
	Memset(sBagPocketArrangement.tmRam, 0, sBagPocketArrangement.tmAmount * sizeof(struct ItemSlot));
}

void PokeDudeRestoreKeyItemsTMs(void)
{
	struct ItemSlot* ptr = *sPokeDudeItemBackupPtr2;
	Memcpy(sBagPocketArrangement.keyItemRam, ptr, NUM_KEY_ITEMS * sizeof(struct ItemSlot));
	Memcpy(sBagPocketArrangement.tmRam, ptr + NUM_KEY_ITEMS, sBagPocketArrangement.tmAmount * sizeof(struct ItemSlot));

	Free(ptr);
}

void StoreBagItemCount(void)
{
	struct ItemSlot* itemMem;
	u16 itemAmount;
	u16 checkLength;
	bool8 tossed;

	for (u8 pocket = 0; pocket < 3; ++pocket)
	{
		tossed = FALSE;
		switch (pocket) {
			case 0:
				itemMem = sBagPocketArrangement.itemRam;
				itemAmount = sBagPocketArrangement.itemAmount;
				break;
			case 1:
				itemMem = sBagPocketArrangement.keyItemRam;
				itemAmount = sBagPocketArrangement.keyItemAmount;
				break;
			default:
				itemMem = sBagPocketArrangement.pokeBallRam;
				itemAmount = sBagPocketArrangement.pokeBallAmount;
		}

		for (checkLength = 0; itemMem[checkLength].itemId != ITEM_NONE; ++checkLength);

		if (checkLength + 1 < itemAmount && itemMem[checkLength + 1].itemId != ITEM_NONE)
		{
			tossed = TRUE;
			++checkLength;

			for (; itemMem[checkLength].itemId != ITEM_NONE; ++checkLength);
		}

		if (tossed)
			checkLength -= 1;

		sBagItemAmounts[pocket] = checkLength;
	}
}

u16 GetNumItemsInPocket(u8 pocket)
{
	if (pocket > 2)
		return 0;

	if (pocket == POCKET_ITEMS - 1)
	{
		u8 view = GetShownItemsPocketView();
		if (view < BAG_VIEW_COUNT)
			return gBagViewState.sliceCount[view];
	}

	return sBagItemAmounts[pocket];
}

#define sCurrentBagPocket (*((u8*) 0x203AD02))
u16 GetCurrentPocketItemAmount(void)
{
	return GetNumItemsInPocket(sCurrentBagPocket);
}

u16 CountTMsInBag(void)
{
	u32 i, count;
	struct ItemSlot* itemMem = sBagPocketArrangement.tmRam;
	u16 amount = sBagPocketArrangement.tmAmount;

	for (i = 0, count = 0; i < amount; ++i)
	{
		if (itemMem[i].itemId != ITEM_NONE
		&& itemMem[i].quantity > 0)
		{
			u16 id = TMIdFromItemId(itemMem[i].itemId);
			if (id < NUM_TMS)
				++count;
		}	
	}

	return count;
}

bool8 DoesBagHaveBerry(void)
{
	if (CheckBagHasItem(ITEM_BERRY_POUCH, 1)
	&& sBagBerries[0].itemId != 0) //At least one berry in berry pouch
		return gSpecialVar_LastResult = 1;

	return gSpecialVar_LastResult = 0;
}

void CompactItemsInBagPocket(struct ItemSlot* itemSlots, u16 amount)
{
	u16 sortAmount = amount - 1;
	s8 (*func)(struct ItemSlot*, struct ItemSlot*) = CompareItemsByHavingValue;

	#ifdef VAR_AUTO_SORT_BAG_ITEMS
	if (itemSlots == gBagPockets->itemRam)
	{
		u8 sortStyle = VarGet(VAR_AUTO_SORT_BAG_ITEMS);

		if (sortStyle == 1)
			func = CompareItemsAlphabetically;
		else if (sortStyle == 2)
			func = CompareItemsByType;
		else if (sortStyle == 3)
			func = CompareItemsByMost;
	}
	#endif

	MergeSort(itemSlots, 0, sortAmount, func); //Sort all the null items to the back

	if (itemSlots == gBagPockets->itemRam)
		GroupItemsPocketByView();
}

#ifdef ANTI_MAX_ITEM_CHEAT
static void Task_WipeSingleUseItems(u8 taskId)
{
	if (!gTasks[taskId].data[0])
	{
		Memset(sBagRegularItems, 0, sizeof(struct ItemSlot) * NUM_REGULAR_ITEMS);
		Memset(sBagPokeBalls, 0, sizeof(struct ItemSlot) * NUM_POKE_BALLS);
		Memset(sBagBerries, 0, sizeof(struct ItemSlot) * NUM_BERRIES);
		gTasks[taskId].data[0] = TRUE; //Only wipe once
	}

	if (FuncIsActiveTask(Task_BagMenu_HandleInput))
	{
		//Close bag so it reloads properly
		DestroyTask(taskId);
		taskId = FindTaskIdByFunc(Task_BagMenu_HandleInput);
		gTasks[taskId].func = ItemMenu_StartFadeToExitCallback;
	}
}
#endif


//Functions For Sorting Bag/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define gMenuText_Use (const u8*) 0x84161a0
#define gMenuText_Toss (const u8*) 0x84161a4
#define gMenuText_Register (const u8*) 0x84161a9
#define gMenuText_Give (const u8*) 0x84161b2
#define gText_Cancel2 (const u8*) 0x84161c1
#define gMenuText_Check (const u8*) 0x84161e9
#define gMenuText_Open (const u8*) 0x84161f4
#define gMenuText_Walk (const u8*) 0x84161bc
#define gMenuText_Deselect (const u8*) 0x84161f9
#define gText_EmptyString2 (const u8*) 0x84161cd

#define ItemMenu_UseOutOfBattle (void*) 0x8109c51
#define ItemMenu_Toss (void*) 0x8109cc1
#define ItemMenu_Register (void*) 0x810a001
#define ItemMenu_Give (void*) 0x810a0a9
#define ItemMenu_Cancel (void*) 0x810a2dd
#define ItemMenu_UseInBattle (void*) 0x810a325
#define ItemMenu_Register (void*) 0x810a001

extern const u8 gText_WantToSortItems[];
extern const u8 gMenuText_ByType[];
extern const u8 gMenuText_ByName[];
extern const u8 gMenuText_ByMost[];
extern const u8 gMenuText_ByLeast[];
extern const u8 gMenuText_ByAmount[];
extern const u8 gText_type[];
extern const u8 gText_name[];
extern const u8 gText_most[];
extern const u8 gText_least[];
extern const u8 gText_amount[];
extern const u8 gText_SortItemsBy[];
extern const u8 gText_ItemsSortedBy[];
extern const u8 gMenuText_FreeSpace[];
extern const u8 gMenuText_PutBack[];

enum
{
	SORT_ALPHABETICALLY,
	SORT_BY_TYPE,
	SORT_BY_LEAST,
	SORT_BY_MOST,
	SORT_BY_AMOUNT,
};

enum
{
	BAG_MENU_OPTION_CANCEL = 4,

	BAG_MENU_OPTION_BY_NAME = 12,
	BAG_MENU_OPTION_BY_TYPE,
	BAG_MENU_OPTION_BY_MOST,
	BAG_MENU_OPTION_BY_LEAST,
	BAG_MENU_OPTION_BY_AMOUNT,
	BAG_MENU_OPTION_FREE_SPACE,
	BAG_MENU_OPTION_PUT_BACK,
};

const struct YesNoFuncTable sYesNoSortFunctions = {BagMenu_ConfirmSort, BagMenu_CancelSort};

const u8* const sSortTypeStrings[] =
{
	[SORT_ALPHABETICALLY] = gText_name,
	[SORT_BY_TYPE] = gText_type,
	[SORT_BY_LEAST] = gText_least,
	[SORT_BY_MOST] = gText_most,
	[SORT_BY_AMOUNT] = gText_amount,
};

const struct MenuAction sItemMenuActions[] =
{
	{gMenuText_Use, 		{ItemMenu_UseOutOfBattle}},
	{gMenuText_Toss, 		{ItemMenu_Toss}},
	{gMenuText_Register, 	{ItemMenu_Register}},
	{gMenuText_Give, 		{ItemMenu_Give}},
	{gText_Cancel2, 		{ItemMenu_Cancel}},
	{gMenuText_Use, 		{ItemMenu_UseInBattle}},
	{gMenuText_Check, 		{ItemMenu_UseOutOfBattle}},
	{gMenuText_Open, 		{ItemMenu_UseOutOfBattle}},
	{gMenuText_Open, 		{ItemMenu_UseInBattle}},
	{gMenuText_Walk, 		{ItemMenu_UseOutOfBattle}},
	{gMenuText_Deselect, 	{ItemMenu_Register}},
	{gText_EmptyString2, 	{NULL}},
	[BAG_MENU_OPTION_BY_NAME] = 	{gMenuText_ByName, 		{BagMenu_SortByName}},
	[BAG_MENU_OPTION_BY_TYPE] = 	{gMenuText_ByType, 		{BagMenu_SortByType}},
	[BAG_MENU_OPTION_BY_MOST] = 	{gMenuText_ByMost, 		{BagMenu_SortByMost}},
	[BAG_MENU_OPTION_BY_LEAST] =	{gMenuText_ByLeast, 	{BagMenu_SortByLeast}},
	[BAG_MENU_OPTION_BY_AMOUNT] =	{gMenuText_ByAmount, 	{BagMenu_SortByAmount}},
	[BAG_MENU_OPTION_FREE_SPACE] =	{gMenuText_FreeSpace, 	{ItemMenu_ToggleFreeSpace}},
	[BAG_MENU_OPTION_PUT_BACK] =	{gMenuText_PutBack, 	{ItemMenu_ToggleFreeSpace}},
};

#define ITEMMENUACTION_USE 0
#define ITEMMENUACTION_TOSS 1
#define ITEMMENUACTION_GIVE 3
#define sContextMenuItems_ItemsPocket ((const u8*) 0x8452F18) //Use, Give, Toss, Cancel

static const u8 sContextMenuItems_ToFreeSpace[] =
{
	ITEMMENUACTION_USE,
	ITEMMENUACTION_GIVE,
	ITEMMENUACTION_TOSS,
	BAG_MENU_OPTION_FREE_SPACE,
	BAG_MENU_OPTION_CANCEL,
};

static const u8 sContextMenuItems_OutOfFreeSpace[] =
{
	ITEMMENUACTION_USE,
	ITEMMENUACTION_GIVE,
	ITEMMENUACTION_TOSS,
	BAG_MENU_OPTION_PUT_BACK,
	BAG_MENU_OPTION_CANCEL,
};

const u8 gBagMenuSortItems[] =
{
	BAG_MENU_OPTION_BY_NAME,
	BAG_MENU_OPTION_BY_TYPE,
	//BAG_MENU_OPTION_BY_MOST,
	//BAG_MENU_OPTION_BY_LEAST,
	BAG_MENU_OPTION_BY_AMOUNT,
	BAG_MENU_OPTION_CANCEL,
};

const u8 gBagMenuSortKeyItems[] =
{
	BAG_MENU_OPTION_BY_NAME,
	BAG_MENU_OPTION_CANCEL,
};

const u8 gBagMenuSortPokeBalls[] =
{
	BAG_MENU_OPTION_BY_NAME,
	//BAG_MENU_OPTION_BY_MOST,
	//BAG_MENU_OPTION_BY_LEAST,
	BAG_MENU_OPTION_BY_AMOUNT,
	BAG_MENU_OPTION_CANCEL,
};

static s8 CompareBerries(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	u8 id1 = BerryIdFromItemId(itemSlot1->itemId);
	u8 id2 = BerryIdFromItemId(itemSlot2->itemId);

	if (id1 < id2)
		return -1;
	else if (id1 > id2)
		return 1;

	return 0;
}

static s8 CompareTMs(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	u8 id1 = TMIdFromItemId(itemSlot1->itemId);
	u8 id2 = TMIdFromItemId(itemSlot2->itemId);

	#ifndef TMS_BEFORE_HMS
	if (id1 <= NUM_TMS && id2 > NUM_TMS)
		return -1;
	else if (id2 <= NUM_TMS && id1 > NUM_TMS)
		return 1;
	#else
	// if (id2 <= NUM_TMS && id1 > NUM_TMS)
	// 	return -1;
	// else if (id1 <= NUM_TMS && id2 > NUM_TMS)
	// 	return 1;
	#endif
	if (id1 < id2)
		return -1;
	else if (id2 > id1)
		return 1;
	return 0;
}

void SortBerriesOrTMHMs(struct BagPocket* bagPocket)
{
	s8 (*func)(struct ItemSlot*, struct ItemSlot*);
	u16 itemAmount = bagPocket->capacity;

	if (bagPocket->itemSlots == sBagPocketArrangement.tmRam)
		func = CompareTMs;
	else
		func = CompareBerries;

	MergeSort(bagPocket->itemSlots, 0, itemAmount - 1, func);
}

static s8 CompareItemsAlphabetically(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	u16 item1 = itemSlot1->itemId;
	u16 item2 = itemSlot2->itemId;

	if (item1 == ITEM_NONE)
		return 1;
	else if (item2 == ITEM_NONE)
		return -1;

	const u8* name1 = ItemId_GetName(item1);
	const u8* name2 = ItemId_GetName(item2);

	for (int i = 0; ; ++i)
	{
		if (name1[i] == EOS && name2[i] != EOS)
			return -1;
		else if (name1[i] != EOS && name2[i] == EOS)
			return 1;
		else if (name1[i] == EOS && name2[i] == EOS)
			return 0;

		if (name1[i] < name2[i])
			return -1;
		else if (name1[i] > name2[i])
			return 1;
	}

	return 0; //Will never be reached
}

static s8 CompareItemsByType(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	//Null items go last
	u8 type1 = (itemSlot1->itemId == ITEM_NONE) ? 0xFF : gItemsByType[itemSlot1->itemId];
	u8 type2 = (itemSlot2->itemId == ITEM_NONE) ? 0xFF : gItemsByType[itemSlot2->itemId];

	if (type1 < type2)
		return -1;
	else if (type1 > type2)
		return 1;

	return CompareItemsAlphabetically(itemSlot1, itemSlot2); //Items are of same type so sort alphabetically
}

static s8 CompareItemsByMost(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	u16 quantity1 = itemSlot1->quantity;
	u16 quantity2 = itemSlot2->quantity;

	if (itemSlot1->itemId == ITEM_NONE)
		return 1;
	else if (itemSlot2->itemId == ITEM_NONE)
		return -1;

	if (quantity1 < quantity2)
		return 1;
	else if (quantity1 > quantity2)
		return -1;

	return CompareItemsAlphabetically(itemSlot1, itemSlot2); //Items have same quantity so sort alphabetically
}

static s8 CompareItemsByLeast(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	u16 quantity1 = itemSlot1->quantity;
	u16 quantity2 = itemSlot2->quantity;

	if (itemSlot1->itemId == ITEM_NONE)
		return 1;
	else if (itemSlot2->itemId == ITEM_NONE)
		return -1;

	if (quantity1 < quantity2)
		return -1;
	else if (quantity1 > quantity2)
		return 1;

	return CompareItemsAlphabetically(itemSlot1, itemSlot2); //Items have same quantity so sort alphabetically
}

static s8 CompareItemsByHavingValue(struct ItemSlot* itemSlot1, struct ItemSlot* itemSlot2)
{
	if (itemSlot1->itemId == ITEM_NONE)
		return 1;
	else if (itemSlot2->itemId == ITEM_NONE)
		return -1;

	#ifdef ANTI_MAX_ITEM_CHEAT
	ANTI_MAX_ITEM_CHEAT
	#endif

	if (itemSlot1->quantity == 0)
	{
		itemSlot1->itemId = ITEM_NONE; //Remove bugged items
		return 1;
	}
	else if (itemSlot2->quantity == 0)
	{
		itemSlot2->itemId = ITEM_NONE; //Remove bugged items
		return -1;
	}

	return 0;
}

static s8 (*GetBagSortComparator(u8 type))(struct ItemSlot*, struct ItemSlot*)
{
	switch (type) {
		case SORT_ALPHABETICALLY:
			return CompareItemsAlphabetically;
		case SORT_BY_LEAST:
			return CompareItemsByLeast;
		case SORT_BY_MOST:
		case SORT_BY_AMOUNT:
			return CompareItemsByMost;
		default:
			return CompareItemsByType;
	}
}

void SortItemsInBag(u8 pocket, u8 type)
{
	struct ItemSlot* itemMem;
	u16 itemAmount;

	switch (pocket) {
		case 0:
			itemMem = sBagPocketArrangement.itemRam;
			itemAmount = sBagPocketArrangement.itemAmount;
			break;
		case 1:
			itemMem = sBagPocketArrangement.keyItemRam;
			itemAmount = sBagPocketArrangement.keyItemAmount;
			break;
		default:
			itemMem = sBagPocketArrangement.pokeBallRam;
			itemAmount = sBagPocketArrangement.pokeBallAmount;
	}

	MergeSort(itemMem, 0, itemAmount - 1, GetBagSortComparator(type));

	if (pocket == POCKET_ITEMS - 1)
		GroupItemsPocketByView();
}

//Sorting from inside the bag only reorders the pocket being looked at
static void SortItemsInShownBagPocket(u8 type)
{
	u8 view = GetShownItemsPocketView();

	if (gBagMenuState.pocket == POCKET_ITEMS - 1 && view < BAG_VIEW_COUNT)
	{
		u16 start = gBagViewState.sliceStart[view];
		u16 count = gBagViewState.sliceCount[view];

		if (count > 1)
			MergeSort(gBagPockets->itemRam, start, start + count - 1, GetBagSortComparator(type));
	}
	else
		SortItemsInBag(gBagMenuState.pocket, type);
}

void MergeSort(struct ItemSlot* array, u32 low, u32 high, s8 (*comparator)(struct ItemSlot*, struct ItemSlot*))
{
	if (high <= low)
		return;

	u32 mid = low + (high - low) / 2;
	MergeSort(array, low, mid, comparator); //Sort left half.
	MergeSort(array, mid + 1, high, comparator); //Sort right half.
	Merge(array, low, mid, high, comparator); //Merge results.
}

//Can't be declared static or blows the stack
void Merge(struct ItemSlot* array, u32 low, u32 mid, u32 high, s8 (*comparator)(struct ItemSlot*, struct ItemSlot*))
{
	u32 i = low;
	u32 j = mid + 1;
	struct ItemSlot aux[high + 1];

	for (u32 k = low; k <= high; ++k)
		aux[k] = array[k];

	for (u32 k = low; k <= high; ++k)
	{ //Merge back to a[low..high]
		if (i > mid)
			array[k] = aux[j++];
		else if (j > high)
			array[k] = aux[i++];
		else if (comparator(&aux[j], &aux[i]) < 0)
			array[k] = aux[j++];
		else
			array[k] = aux[i++];
	}
}

static void FinishBagSortIntro(u8 taskId)
{
	ClearWindowTilemap(GetBagWindow(0xA));
	ClearWindowTilemap(GetBagWindow(6));
	HideBagWindow(0xA);
	HideBagWindow(6);
	PutWindowTilemap(0);

	StringExpandPlaceholders(gStringVar4, gText_SortItemsBy);
	BagPrintTextOnWindow(ShowBagWindow(6, 1), 2, gStringVar4, 0, 2, 1, 0, 0, 1);
	BagCreateYesNoMenuBottomRight(taskId, &sYesNoSortFunctions);
}

static void BagMenu_SortByName(u8 taskId)
{
	gTasks[taskId].data[2] = SORT_ALPHABETICALLY;
	StringCopy(gStringVar1, sSortTypeStrings[SORT_ALPHABETICALLY]);
	FinishBagSortIntro(taskId);
}

static void BagMenu_SortByType(u8 taskId)
{
	gTasks[taskId].data[2] = SORT_BY_TYPE;
	StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_TYPE]);
	FinishBagSortIntro(taskId);
}

static void BagMenu_SortByMost(u8 taskId)
{
	gTasks[taskId].data[2] = SORT_BY_MOST;
	StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_MOST]);
	FinishBagSortIntro(taskId);
}

static void BagMenu_SortByLeast(u8 taskId)
{
	gTasks[taskId].data[2] = SORT_BY_LEAST;
	StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_LEAST]);
	FinishBagSortIntro(taskId);
}

static void BagMenu_SortByAmount(u8 taskId)
{
	gTasks[taskId].data[2] = SORT_BY_AMOUNT; //Just a copy of greatest->least
	StringCopy(gStringVar1, sSortTypeStrings[SORT_BY_AMOUNT]);
	FinishBagSortIntro(taskId);
}

static void BagMenu_CancelSort(u8 taskId)
{
	s16* data = gTasks[taskId].data;

	HideBagWindow(6);
	PutWindowTilemap(1);
	ScheduleBgCopyTilemapToVram(0);
	#ifdef UNBOUND
	BagMenu_PrintCursor_(data[0], 0);
	#else
	BagMenu_PrintCursor_(data[0], 1);
	#endif
	Task_RedrawArrowsAndReturnToBagMenuSelect(taskId);
}

static void BagMenu_ConfirmSort(u8 taskId)
{
	s16* data = gTasks[taskId].data;
	u16* cursorPos = &gBagMenuState.cursorPos[gBagMenuState.pocket];
	u16* itemsAbove = &gBagMenuState.itemsAbove[gBagMenuState.pocket];

	HideBagWindow(6);
	sItemDescriptionPocket = 0x0; //Sorting Items
	StringCopy(gStringVar1, sSortTypeStrings[data[2]]);
	StringExpandPlaceholders(gStringVar4, gText_ItemsSortedBy);
	BagPrintTextOnWindow(ShowBagWindow(6, 3), 2, gStringVar4, 0, 2, 1, 0, 0, 1);
	SortItemsInShownBagPocket(data[2]);
	DestroyListMenuTask(data[0], cursorPos, itemsAbove);
	PocketCalculateInitialCursorPosAndItemsAbove(gBagMenuState.pocket);
	Bag_BuildListMenuTemplate(gBagMenuState.pocket);
	data[0] = ListMenuInit(gMultiuseListMenuTemplate, *cursorPos, *itemsAbove);
	PlaySE(SE_CORRECT);
	gTasks[taskId].func = Task_SortFinish;
}

static void Task_SortFinish(u8 taskId)
{
	s16* data = gTasks[taskId].data;

	if (gMain.newKeys & (A_BUTTON | B_BUTTON))
	{
		PlaySE(SE_SELECT);
		HideBagWindow(6);
		PutWindowTilemap(1);
		ScheduleBgCopyTilemapToVram(0);
		#ifdef UNBOUND
		BagMenu_PrintCursor_(data[0], 0);
		#else
		BagMenu_PrintCursor_(data[0], 1);
		#endif
		Task_RedrawArrowsAndReturnToBagMenuSelect(taskId);
	}
}

bool8 TrySetupSortBag(u8 taskId)
{
	if (gMain.newKeys & START_BUTTON && gBagMenuState.location == BAG_OPEN_REGULAR)
	{
		BagDestroyPocketScrollArrowPair();
		Var800E = 0xF9F9;
		PlaySE(SE_WIN_OPEN);
		gTasks[taskId].func = Task_ItemContextMenuByLocation;
		return TRUE;
	}

	if (Var800E == 0xF9F9)
		Var800E = 0; //Don't activate sorter

	return FALSE;
}

void LoadBagSorterMenuOptions(void)
{
	switch (gBagMenuState.pocket + 1) {
		case POCKET_KEY_ITEMS:
			sBagContextMenuItemsPtr = gBagMenuSortKeyItems;
			sBagContextMenuNumItems = NELEMS(gBagMenuSortKeyItems);
			break;
		case POCKET_POKE_BALLS:
			sBagContextMenuItemsPtr = gBagMenuSortPokeBalls;
			sBagContextMenuNumItems = NELEMS(gBagMenuSortPokeBalls);
			break;
		default:
			sBagContextMenuItemsPtr = gBagMenuSortItems;
			sBagContextMenuNumItems = NELEMS(gBagMenuSortItems);
			break;
	}
}

void LoadBagContextMenuOptions(void)
{
	if (Var800E == 0xF9F9) //Sort indicator, see TrySetupSortBag
	{
		LoadBagSorterMenuOptions();
		return;
	}

	if (GetShownItemsPocketView() < BAG_VIEW_COUNT
	&& gBagMenuState.location == BAG_OPEN_REGULAR
	&& gBagMenuState.pocket == POCKET_ITEMS - 1
	&& sBagContextMenuItemsPtr == sContextMenuItems_ItemsPocket) //Mail and link play get their own lists
	{
		if (IsItemInFreeSpace(Var800E))
			sBagContextMenuItemsPtr = sContextMenuItems_OutOfFreeSpace;
		else
			sBagContextMenuItemsPtr = sContextMenuItems_ToFreeSpace;

		sBagContextMenuNumItems = NELEMS(sContextMenuItems_ToFreeSpace);
	}
}

void PrintBagSortItemQuestion(u8 windowId)
{
	BagPrintTextOnWindow(windowId, 2, gText_WantToSortItems, 0, 2, 1, 0, 0, 1);
}

//Bag Scroll Speed
#define tItemIndex data[0]
void Task_PrintItemDescriptionOnKeyRelease(u8 taskId)
{
	if (JOY_NEW_AND_REPEATED(B_BUTTON | SELECT_BUTTON))
	{
		//Closing the bag or moving items
		DestroyTask(taskId);
	}
	else if ((JOY_NEW(DPAD_LEFT) && CanSwitchBagPocket(FALSE))
		  || (JOY_NEW(DPAD_RIGHT) && CanSwitchBagPocket(TRUE))) //The bag only switches on a fresh press
	{
		//Changed pockets
		//Pressing Left & Right otherwise shouldn't destroy the task
		DestroyTask(taskId);
	}
	else if (JOY_NEW_AND_REPEATED(A_BUTTON | START_BUTTON) //Selecting item or sorting items
		|| (!JOY_HELD(DPAD_DOWN) && !JOY_HELD(DPAD_UP))) //Stopped scrolling
	{
		sItemDescriptionPocket = gBagMenuState.pocket + 1; //Update description's pocket number
		const u8 *description = ItemId_GetDescription(BagGetItemIdByPocketPosition(gBagMenuState.pocket + 1, gTasks[taskId].tItemIndex));
		BagPrintTextOnWindow(1, 2, description, 0, 3, 2, 0, 0, 0);
		DestroyTask(taskId);
	}
}

static void TryDestroyItemDescriptionTask(void)
{
	u8 taskId = FindTaskIdByFunc(Task_PrintItemDescriptionOnKeyRelease);
	if (taskId != 0xFF)
		DestroyTask(taskId);
}

#define Task_WaitAB_RedrawAndReturnToBag (void*) (0x8109f44 | 1)
#define Task_WaitPressAB_AfterSell (void*) (0x810aaf4 | 1)
void PrintItemDescriptionOnMessageWindow(u16 itemIndex)
{
	const u8 *description;
	FillWindowPixelBuffer(1, PIXEL_FILL(0));

	if (itemIndex < GetCurrentPocketItemAmount()) //Not end of bag
	{
		description = ItemId_GetDescription(BagGetItemIdByPocketPosition(gBagMenuState.pocket + 1, itemIndex));

		if (JOY_NEW(DPAD_DOWN | DPAD_UP) //Single item scroll
		|| itemIndex == 0 //Top of bag
		|| sItemDescriptionPocket != gBagMenuState.pocket + 1 //Changed pockets so print some description
		|| sItemDescriptionPocket == 0 //Open bag or post item sort
		|| FuncIsActiveTask(Task_WaitAB_RedrawAndReturnToBag) //Just finished tossing
		|| FuncIsActiveTask(Task_WaitPressAB_AfterSell)) //Just finished selling
		{
			sItemDescriptionPocket = gBagMenuState.pocket + 1;
			BagPrintTextOnWindow(1, 2, description, 0, 3, 2, 0, 0, 0); //Print description right away
			TryDestroyItemDescriptionTask(); //Task no longer needed
		}
		else
		{
			u8 taskId = FindTaskIdByFunc(Task_PrintItemDescriptionOnKeyRelease);
			if (taskId == 0xFF)
				taskId = CreateTask(Task_PrintItemDescriptionOnKeyRelease, 0x0); //Print description when scroll is done

			if (taskId != 0xFF)
				gTasks[taskId].tItemIndex = itemIndex;
			CopyWindowToVram(1, 2); //Blank out description box
			PutWindowTilemap(1);
		}
	}
	else
	{
		sItemDescriptionPocket = gBagMenuState.pocket + 1; //Update description's pocket number
		description = (void*) 0x84162F5; //gText_CloseBag;
		BagPrintTextOnWindow(1, 2, description, 0, 3, 2, 0, 0, 0); //Print description right away
		TryDestroyItemDescriptionTask(); //Task no longer needed
	}
}
#undef tItemIndex

void ForceRedrawItemDescription(void)
{
	sItemDescriptionPocket = 0;
}

void FixCubeCursorDefaultColour(void)
{
	#ifdef UNBOUND
	gMultiuseListMenuTemplate->cursorPal = 1;
	gMultiuseListMenuTemplate->cursorShadowPal = 2;
	#endif
}

#define sListItemTextColor_TmCase_BerryPouch (const u8*) 0x8452F66
void BagListMenuGetItemNameColored(u8 *dest, u16 itemId)
{
	if (itemId == ITEM_TM_CASE || itemId == ITEM_BERRY_POUCH)
		StringCopy(dest, sListItemTextColor_TmCase_BerryPouch);
	else
		dest[0] = EOS; //No special item colour

	dest = StringAppend(dest, ItemId_GetName(itemId));

	u8 levelToAppend = 0;
	u8 minUpgradedLevel = 1;
	switch (itemId)
	{
		#ifdef VAR_MACHO_BRACE_LEVEL
		case ITEM_MACHO_BRACE:
			levelToAppend = VarGet(VAR_MACHO_BRACE_LEVEL);
			minUpgradedLevel = 3;
			break;
		#endif
		#ifdef VAR_POWER_ITEM_LEVEL
		case ITEM_POWER_WEIGHT:
		case ITEM_POWER_BRACER:
		case ITEM_POWER_BELT:
		case ITEM_POWER_LENS:
		case ITEM_POWER_BAND:
		case ITEM_POWER_ANKLET:
			levelToAppend = VarGet(VAR_POWER_ITEM_LEVEL);
			minUpgradedLevel = 2;
			break;
		#endif
		#ifdef VAR_AMULET_COIN_LEVEL
		case ITEM_AMULET_COIN:
		case ITEM_LUCK_INCENSE:
			levelToAppend = VarGet(VAR_AMULET_COIN_LEVEL);
			minUpgradedLevel = 3;
			break;
		#endif
		#ifdef VAR_LUCKY_EGG_LEVEL
		case ITEM_LUCKY_EGG:
			levelToAppend = VarGet(VAR_LUCKY_EGG_LEVEL);
			minUpgradedLevel = 2;
			break;
		#endif
	}

	if (levelToAppend >= minUpgradedLevel)
	{
		dest = StringCopy(dest, sListItemTextColor_TmCase_BerryPouch);
		*dest++ = CHAR_SPACE;
		*dest++ = CHAR_LV;
		ConvertIntToDecimalStringN(dest, levelToAppend, STR_CONV_MODE_LEFT_ALIGN, 2);
	}
}

u16 GetBestBallInBag(void)
{
	u32 i, bestOdds;
	u16 bestBall = ITEM_NONE;
	u8 bankAtk = (IS_SINGLE_BATTLE || BATTLER_ALIVE(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT))) ? GetBattlerAtPosition(B_POSITION_PLAYER_LEFT) : GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
	u8 bankDef = (IS_SINGLE_BATTLE || BATTLER_ALIVE(GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT))) ? GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT) : GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);

	if (IsRaidBattle())
		bankDef = BANK_RAID_BOSS; //Both foes are "KOd", so pick the one that's actually the target

	for (i = 0, bestOdds = 0; i < NUM_POKE_BALLS; ++i)
	{
		u16 item = sBagPokeBalls[i].itemId;
		
		if (item == ITEM_MASTER_BALL)
			continue; //Obviously this is the best, but you don't want to waste it
		else if (item == ITEM_NONE)
			continue;

		u32 odds = GetBaseBallCatchOdds(ItemId_GetType(item), bankAtk, bankDef);

		if (odds > bestOdds)
		{
			bestBall = item;
			bestOdds = odds;
		}
	}

	return bestBall;
}

void StorePokeChipCount(void)
{
	VarSet(0x8005, CountTotalItemQuantityInBag(ITEM_POKE_CHIP));
}

void StoreBottleCapCount(void)
{
	VarSet(0x8005, CountTotalItemQuantityInBag(ITEM_BOTTLE_CAP));
}

void StoreGoldBottleCapCount(void)
{
	VarSet(0x8005, CountTotalItemQuantityInBag(ITEM_GOLD_BOTTLE_CAP));
}

// Removes Pokechips by var 0x4006
void SubtractPokeChipByVar(void)
{
	RemoveBagItem(ITEM_POKE_CHIP, VarGet(0x4006));
}

#define POKE_CHIP_SALE_PRICE 2000
#define MAX_PLAYER_MONEY 999999 // AddMoney clamps here, so anything past it would be paid for and not received

// How StorePokeChipSaleValue describes the sale it just trimmed, so the script can account for a trim
// instead of quoting the player a number they never asked for.
enum PokeChipSaleOutcomes
{
	POKE_CHIP_SALE_WALLET_FULL,		// Not a single chip can be paid for
	POKE_CHIP_SALE_CLAMPED,			// Some of them can
	POKE_CHIP_SALE_WHOLE_AMOUNT,	// All of them can
};

// Trims a sale down to the chips the player's wallet can actually pay for (499 chips at most)
static u16 PokeChipsAffordable(u16 chips)
{
	u32 money = GetMoney(&gSaveBlock1->money);
	u32 room = (money >= MAX_PLAYER_MONEY) ? 0 : MAX_PLAYER_MONEY - money;
	u32 affordable = room / POKE_CHIP_SALE_PRICE;

	return (chips > affordable) ? affordable : chips;
}

// Trims var 0x4006 to what can be paid for and buffers the sale for the confirmation line, so the
// figures quoted are the ones PayForPokeChipSale goes on to honour.
// Returns: LastResult: one of PokeChipSaleOutcomes, so the game can explain why they aren't paying for more than the player's wallet can hold.
//			BUFFER2: chips actually being bought, replacing the number the player asked to sell.
//			BUFFER3: the payout. It passes 0xFFFF from 33 chips up, so it goes straight into the
//				     string buffer instead of through a var.
void StorePokeChipSaleValue(void)
{
	u16 requested = VarGet(0x4006);
	u16 chips = PokeChipsAffordable(requested);

	VarSet(0x4006, chips);
	ConvertIntToDecimalStringN(gStringVar2, chips, STR_CONV_MODE_LEFT_ALIGN, 3);
	ConvertIntToDecimalStringN(gStringVar3, chips * POKE_CHIP_SALE_PRICE, STR_CONV_MODE_LEFT_ALIGN, 8);

	if (chips == 0)
		gSpecialVar_LastResult = POKE_CHIP_SALE_WALLET_FULL;
	else if (chips < requested)
		gSpecialVar_LastResult = POKE_CHIP_SALE_CLAMPED;
	else
		gSpecialVar_LastResult = POKE_CHIP_SALE_WHOLE_AMOUNT;
}

// Pays out the sale of var 0x4006 PokeChips and takes them out of the bag. StorePokeChipSaleValue has
// already trimmed that var to what fits, so every chip removed here is one the player was paid for.
void PayForPokeChipSale(void)
{
	u16 chips = PokeChipsAffordable(VarGet(0x4006));

	AddMoney(&gSaveBlock1->money, chips * POKE_CHIP_SALE_PRICE);
	RemoveBagItem(ITEM_POKE_CHIP, chips);
}
