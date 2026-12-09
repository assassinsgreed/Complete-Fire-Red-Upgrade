#include "defines.h"
#include "../include/list_menu.h"
#include "../include/malloc.h"
#include "../include/menu.h"
#include "../include/new_menu_helpers.h"
#include "../include/script.h"
#include "../include/script_menu.h"
#include "../include/sound.h"
#include "../include/string_util.h"
#include "../include/text.h"
#include "../include/window.h"
#include "../include/constants/flags.h"
#include "../include/constants/songs.h"

/*
gym_team_memory.c
	remembers the species in the player's party when each gym badge is won, for an NPC to recite later.

	Recording happens in ShowBadgeIcon, which every gym's badge script already calls.
	Saves from before this feature, or badges won before it existed, read back as all SPECIES_NONE.

	Script use (see EventScript_Ascension_Tower_GymTeamMemory):
		callasm GymTeamMemory_CountBadges
		LASTRESULT: number of badges owned

		setvar 0x8000 <badge to start the cursor on>
		callasm GymTeamMemory_ShowBadgeMenu
		waitstate
		LASTRESULT: the chosen badge index, or GYM_MEMORY_CANCELLED

		setvar 0x8000 <badge index>
		callasm GymTeamMemory_BufferBadge
		LASTRESULT: GYM_MEMORY_TEAM    - [BUFFER1] = badge name, [FD][0C] = species list
		            GYM_MEMORY_UNKNOWN - [BUFFER1] = badge name, nothing recorded for it
*/

#define NUM_BADGES 8

#define GYM_MEMORY_TEAM    1
#define GYM_MEMORY_UNKNOWN 2
#define GYM_MEMORY_CANCELLED 0x7F

#define MENU_WIDTH 14 //Tiles; "Roundabout Badge" past the cursor is ~102 px
#define MENU_LEFT 0 //Top-left corner; CreateWindowFromRect adds 1 for the frame
#define MENU_MAX_SHOWN 6 //Frame stays above the message box's top border
#define MENU_ROW_HEIGHT 16 //Font 2's 14 px + itemVerticalPadding 2
#define MENU_ARROW_TAG 0x5A0D

#define tListTaskId  data[0]
#define tWindowId    data[1]
#define tArrowTaskId data[2]
#define tScroll      data[3] //Read by the scroll arrows through a pointer
#define tItemsLo     data[4] //Malloc'd ListMenuItem array, split across two halfwords
#define tItemsHi     data[5]

#define MSGBOX_FONT 2
#define TEXT_BOX_WIDTH 206 //208 is the hard edge; 206 is what shipped text stays within

extern const u8 gText_AscensionTower_GymTeamMemory_And[];
extern const u8 gText_AscensionTower_GymTeamMemory_TerrainBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_PatchBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_StormcloudBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_RoundaboutBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_TacticianBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_TalentBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_SupportBadge[];
extern const u8 gText_AscensionTower_GymTeamMemory_DoubleBadge[];

static const u8* const sBadgeNames[NUM_BADGES] =
{
	gText_AscensionTower_GymTeamMemory_TerrainBadge,
	gText_AscensionTower_GymTeamMemory_PatchBadge,
	gText_AscensionTower_GymTeamMemory_StormcloudBadge,
	gText_AscensionTower_GymTeamMemory_RoundaboutBadge,
	gText_AscensionTower_GymTeamMemory_TacticianBadge,
	gText_AscensionTower_GymTeamMemory_TalentBadge,
	gText_AscensionTower_GymTeamMemory_SupportBadge,
	gText_AscensionTower_GymTeamMemory_DoubleBadge,
};

void RecordGymTeam(u32 badge)
{
	u32 i, count = 0;

	if (badge >= NUM_BADGES)
		return;

	for (i = 0; i < PARTY_SIZE; ++i)
	{
		u16 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL);

		if (species != SPECIES_NONE && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG, NULL))
			gGymTeams[badge][count++] = species;
	}

	while (count < PARTY_SIZE)
		gGymTeams[badge][count++] = SPECIES_NONE;
}

static const u8 sSpace[] = {CHAR_SPACE, EOS};

static u8* AppendWord(u8* dest, const u8* word, u32* lineWidth, bool8* onFirstLine)
{
	u32 wordWidth = GetStringWidth(MSGBOX_FONT, word, 0);
	u32 spaceWidth = GetStringWidth(MSGBOX_FONT, sSpace, 0);

	if (*lineWidth != 0)
	{
		if (*lineWidth + spaceWidth + wordWidth > TEXT_BOX_WIDTH)
		{
			*dest++ = *onFirstLine ? CHAR_NEWLINE : CHAR_PROMPT_SCROLL;
			*onFirstLine = FALSE;
			*lineWidth = 0;
		}
		else
		{
			*dest++ = CHAR_SPACE;
			*lineWidth += spaceWidth;
		}
	}

	dest = StringCopy(dest, word);
	*lineWidth += wordWidth;
	return dest;
}

//Writes "A, B, C and D." wrapped to the message box
static void BufferGymTeamList(u8* dest, const u16* team, u32 count)
{
	u8 word[POKEMON_NAME_LENGTH + 3];
	u32 i, lineWidth = 0;
	bool8 onFirstLine = TRUE;

	*dest = EOS;

	for (i = 0; i < count; ++i)
	{
		u8* end;

		if (i != 0 && i == count - 1)
			dest = AppendWord(dest, gText_AscensionTower_GymTeamMemory_And, &lineWidth, &onFirstLine);

		GetSpeciesName(word, team[i]);
		end = word + StringLength(word);
		*end++ = (i + 2 < count) ? CHAR_COMMA : (i + 1 == count) ? CHAR_PERIOD : EOS;
		*end = EOS;

		dest = AppendWord(dest, word, &lineWidth, &onFirstLine);
	}
}

void GymTeamMemory_CountBadges(void)
{
	u32 badge, count = 0;

	for (badge = 0; badge < NUM_BADGES; ++badge)
	{
		if (FlagGet(FLAG_BADGE01_GET + badge))
			++count;
	}

	gSpecialVar_LastResult = count;
}

static void FinishBadgeMenu(u8 taskId, u16 result)
{
	struct Task* task = &gTasks[taskId];

	DestroyListMenuTask(task->tListTaskId, NULL, NULL);
	if (task->tArrowTaskId != 0xFF)
		RemoveScrollIndicatorArrowPair(task->tArrowTaskId);
	DestroyScriptMenuWindow(task->tWindowId);
	Free((void*) ((u16) task->tItemsLo | ((u32) (u16) task->tItemsHi << 16)));
	DestroyTask(taskId);

	gSpecialVar_LastResult = result;
	EnableBothScriptContexts();
}

static void BadgeMenuMoveCursorFunc(unusedArg s32 itemIndex, bool8 onInit, unusedArg struct ListMenu* list)
{
	if (!onInit)
		PlaySE(SE_SELECT);
}

static void Task_GymTeamMemoryBadgeMenu(u8 taskId)
{
	struct Task* task = &gTasks[taskId];
	s32 input = ListMenu_ProcessInput(task->tListTaskId);

	ListMenuGetScrollAndRow(task->tListTaskId, (u16*) &task->tScroll, NULL);

	switch (input)
	{
		case LIST_NOTHING_CHOSEN:
			break;
		case LIST_CANCEL: //B, or A on Cancel
			PlaySE(SE_SELECT);
			FinishBadgeMenu(taskId, GYM_MEMORY_CANCELLED);
			break;
		default:
			PlaySE(SE_SELECT);
			FinishBadgeMenu(taskId, input);
			break;
	}
}

void GymTeamMemory_ShowBadgeMenu(void)
{
	struct ListMenuTemplate template = {0};
	struct ListMenuItem* items;
	struct Task* task;
	u32 badge, count = 0, shown, startRow = 0, scroll, row;
	u8 taskId;

	items = Malloc(sizeof(struct ListMenuItem) * (NUM_BADGES + 1));
	if (items == NULL)
	{
		gSpecialVar_LastResult = GYM_MEMORY_CANCELLED;
		EnableBothScriptContexts();
		return;
	}

	for (badge = 0; badge < NUM_BADGES; ++badge)
	{
		if (FlagGet(FLAG_BADGE01_GET + badge))
		{
			if (badge == Var8000)
				startRow = count;
			items[count].name = sBadgeNames[badge];
			items[count].id = badge;
			++count;
		}
	}

	items[count].name = gText_Cancel;
	items[count].id = LIST_CANCEL; //A on it comes back as a cancel
	++count;

	shown = min(count, MENU_MAX_SHOWN);
	scroll = (startRow >= shown) ? startRow - shown + 1 : 0;
	row = startRow - scroll;

	taskId = CreateTask(Task_GymTeamMemoryBadgeMenu, 80);
	task = &gTasks[taskId];
	task->tItemsLo = (u32) items;
	task->tItemsHi = (u32) items >> 16;
	task->tScroll = scroll;
	task->tWindowId = CreateWindowFromRect(MENU_LEFT, 0, MENU_WIDTH, shown * 2);
	SetStandardWindowBorderStyle(task->tWindowId, FALSE);

	template.items = items;
	template.moveCursorFunc = BadgeMenuMoveCursorFunc;
	template.totalItems = count;
	template.maxShowed = shown;
	template.windowId = task->tWindowId;
	template.item_X = 8;
	template.upText_Y = 1;
	template.cursorPal = 2;
	template.fillValue = 1;
	template.cursorShadowPal = 3;
	template.itemVerticalPadding = MENU_ROW_HEIGHT - 14;
	template.fontId = 2;
	task->tListTaskId = ListMenuInit(&template, scroll, row);

	task->tArrowTaskId = 0xFF;
	if (count > shown)
	{
		u32 x = (MENU_LEFT + 1) * 8 + MENU_WIDTH * 4;
		task->tArrowTaskId = AddScrollIndicatorArrowPairParameterized(SCROLL_ARROW_UP, x, 4, 8 + shown * MENU_ROW_HEIGHT + 4,
		                                                              count - shown, MENU_ARROW_TAG, MENU_ARROW_TAG, (u16*) &task->tScroll);
	}

	ScheduleBgCopyTilemapToVram(0);
}

void GymTeamMemory_BufferBadge(void)
{
	u32 badge = Var8000, count;

	if (badge >= NUM_BADGES)
		badge = 0;

	StringCopy(gStringVar1, sBadgeNames[badge]);

	for (count = 0; count < PARTY_SIZE && gGymTeams[badge][count] != SPECIES_NONE; ++count)
		;

	if (count == 0)
	{
		gSpecialVar_LastResult = GYM_MEMORY_UNKNOWN;
		return;
	}

	BufferGymTeamList(gStringVarC, gGymTeams[badge], count);
	gSpecialVar_LastResult = GYM_MEMORY_TEAM;
}
