.thumb
.align 2

.include "../xse_commands.s"
.include "../xse_defines.s"
.include "../asm_defines.s"

@ Each tutor opens the move reminder window with the moves the specific tutor provides
.equ MOVE_TUTOR_MENU_TERRAIN, 0
.equ MOVE_TUTOR_MENU_FERROX, 1
.equ MOVE_TUTOR_MENU_HELEO, 2
.equ MOVE_TUTOR_MENU_DAIMYN, 3
.equ MOVE_TUTOR_MENU_LAPLAZ, 4
.equ MOVE_TUTOR_MENU_BRUCCIE, 5
.equ MOVE_TUTOR_MENU_EMRALDIN, 6
.equ MOVE_TUTOR_MENU_TSARVOSA, 7
.equ MOVE_TUTOR_MENU_UTEYA, 8
.equ MOVE_TUTOR_MENU_FRONTIER_1, 9
.equ MOVE_TUTOR_MENU_FRONTIER_2, 10
.equ MOVE_TUTOR_MENU_FRONTIER_3, 11
.equ MOVE_TUTOR_MENU_FRONTIER_4, 12

@ Vars used:
@ 0x8000 - The MOVE_TUTOR_MENU_* to open
@ 0x8005 - The chosen move's tutor # in DPE (0 based), set by the menu
@ 0x8006 - The chosen move, set by the menu
@ 0x4000 - The cost to teach the chosen move, set by the menu

.global EventScript_Tutors_Terrain
EventScript_Tutors_Terrain:
    setvar 0x8000 MOVE_TUTOR_MENU_TERRAIN
    goto ShowTutorMenu

.global EventScript_Tutors_Ferrox
EventScript_Tutors_Ferrox:
    setvar 0x8000 MOVE_TUTOR_MENU_FERROX
    goto ShowTutorMenu

.global EventScript_Tutors_Heleo
EventScript_Tutors_Heleo:
    setvar 0x8000 MOVE_TUTOR_MENU_HELEO
    goto ShowTutorMenu

.global EventScript_Tutors_Daimyn
EventScript_Tutors_Daimyn:
    setvar 0x8000 MOVE_TUTOR_MENU_DAIMYN
    goto ShowTutorMenu

.global EventScript_Tutors_Laplaz
EventScript_Tutors_Laplaz:
    setvar 0x8000 MOVE_TUTOR_MENU_LAPLAZ
    goto ShowTutorMenu

.global EventScript_Tutors_Bruccie
EventScript_Tutors_Bruccie:
    setvar 0x8000 MOVE_TUTOR_MENU_BRUCCIE
    goto ShowTutorMenu

.global EventScript_Tutors_Emraldin
EventScript_Tutors_Emraldin:
    setvar 0x8000 MOVE_TUTOR_MENU_EMRALDIN
    goto ShowTutorMenu

.global EventScript_Tutors_Tsarvosa
EventScript_Tutors_Tsarvosa:
    setvar 0x8000 MOVE_TUTOR_MENU_TSARVOSA
    goto ShowTutorMenu

.global EventScript_Tutors_Uteya
EventScript_Tutors_Uteya:
    setvar 0x8000 MOVE_TUTOR_MENU_UTEYA
    goto ShowTutorMenu

.global EventScript_Tutors_BattleFrontier1
EventScript_Tutors_BattleFrontier1:
    setvar 0x8000 MOVE_TUTOR_MENU_FRONTIER_1
    goto ShowTutorMenu

.global EventScript_Tutors_BattleFrontier2
EventScript_Tutors_BattleFrontier2:
    setvar 0x8000 MOVE_TUTOR_MENU_FRONTIER_2
    goto ShowTutorMenu

.global EventScript_Tutors_BattleFrontier3
EventScript_Tutors_BattleFrontier3:
    setvar 0x8000 MOVE_TUTOR_MENU_FRONTIER_3
    goto ShowTutorMenu

.global EventScript_Tutors_BattleFrontier4
EventScript_Tutors_BattleFrontier4:
    setvar 0x8000 MOVE_TUTOR_MENU_FRONTIER_4
    goto ShowTutorMenu

ShowTutorMenu:
    closemessage
    callasm MoveTutorMenu_Open
    waitstate
    compare LASTRESULT FALSE
    if equal _goto cancelled @ Player backed out of the menu
    bufferattack 0x0 0x8006
    call teachmove
    return

// Common
teachmove:
    msgbox gText_Tutors_ChoosePokemon MSG_NORMAL
    special 0x18D
    waitstate
    compare LASTRESULT YES
    if false _goto cancelled @ Pokemon couldn't learn move, or player cancelled
    sound 0xF8 @ Money SE
    waitse
    removeitem ITEM_POKE_CHIP 0x4000
    incrementgamestat 3
    return

cancelled:
    msgbox gText_TutoringRejected MSG_NORMAL
    return

return:
    return
