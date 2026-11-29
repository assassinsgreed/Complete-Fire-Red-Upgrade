.thumb
.align 2

.include "../xse_commands.s"
.include "../xse_defines.s"

@ The modifiers themselves live in src/game_modifiers_menu.c. Every PC's main menu also opens it.
.global SignScript_AnthraTown_GameModifiersPC
SignScript_AnthraTown_GameModifiersPC:
	lock
	sound 0x4 @Log on SE
	setmaptile 0x1 0x1 0x28A 0x1 @ PC On, impassable
	special 0x8E @ Refresh map tiles
	msgboxsign
	msgbox gText_GameModifiers_BootingUpPC MSG_NORMAL
	callasm OpenGameModifiersMenu
	waitstate
	goto GameModifiers_End

GameModifiers_End:
	sound 0x3 @Log off SE
	setmaptile 0x1 0x1 0x288 0x1 @ PC Off, impassable
	special 0x8E @ Refresh map tiles
	msgboxsign
	msgbox gText_GameModifiers_LoggingOff MSG_KEEPOPEN
	msgboxnormal
	release
	end

.global SystemScript_KonamiCodeUnlockedGameModifiers
SystemScript_KonamiCodeUnlockedGameModifiers:
	lockall
	playse 0x19 @ Correct
	msgbox gText_GameModifiers_KonamiCodeUnlockedAll MSG_NORMAL
	releaseall
	end
