.thumb
.align 2

.include "../xse_commands.s"
.include "../xse_defines.s"
.include "../asm_defines.s"

.equ GYM_MEMORY_TEAM, 1
.equ GYM_MEMORY_UNKNOWN, 2
.equ GYM_MEMORY_CANCELLED, 0x7F

@ NPC who recites the party the player had when a chosen gym badge was won (src/gym_team_memory.c)
.global EventScript_Ascension_Tower_GymTeamMemory
EventScript_Ascension_Tower_GymTeamMemory:
    lock
    faceplayer
    callasm GymTeamMemory_CountBadges
    compare LASTRESULT 0
    if equal _goto EventScript_Ascension_Tower_GymTeamMemory_NoBadges
    setvar 0x8000 0
    msgbox gText_AscensionTower_GymTeamMemory_Intro MSG_KEEPOPEN
EventScript_Ascension_Tower_GymTeamMemory_Menu:
    callasm GymTeamMemory_ShowBadgeMenu
    waitstate
    compare LASTRESULT GYM_MEMORY_CANCELLED
    if equal _goto EventScript_Ascension_Tower_GymTeamMemory_End
    copyvar 0x8000 LASTRESULT @ Also reopens the list on this badge
    callasm GymTeamMemory_BufferBadge
    compare LASTRESULT GYM_MEMORY_UNKNOWN
    if equal _call EventScript_Ascension_Tower_GymTeamMemory_Unknown
    compare LASTRESULT GYM_MEMORY_TEAM
    if equal _call EventScript_Ascension_Tower_GymTeamMemory_Team
    msgbox gText_AscensionTower_GymTeamMemory_AnotherBadge MSG_KEEPOPEN
    goto EventScript_Ascension_Tower_GymTeamMemory_Menu

EventScript_Ascension_Tower_GymTeamMemory_End:
    msgbox gText_AscensionTower_GymTeamMemory_Outro MSG_NORMAL
    release
    end

EventScript_Ascension_Tower_GymTeamMemory_Team:
    msgbox gText_AscensionTower_GymTeamMemory_Team MSG_NORMAL
    return

@ Badges won before the game recorded teams (older saves)
EventScript_Ascension_Tower_GymTeamMemory_Unknown:
    msgbox gText_AscensionTower_GymTeamMemory_Unknown MSG_NORMAL
    return

EventScript_Ascension_Tower_GymTeamMemory_NoBadges:
    msgbox gText_AscensionTower_GymTeamMemory_NoBadges MSG_NORMAL
    release
    end
