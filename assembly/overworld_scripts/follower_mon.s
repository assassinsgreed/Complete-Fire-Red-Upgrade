.text
.thumb
.align 2

.include "../xse_commands.s"
.include "../xse_defines.s"
.include "../asm_defines.s"

@;@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@ Talking to the following Pokemon (see src/follower_mon.c)

.global EventScript_FollowerMon
EventScript_FollowerMon:
	lock
	faceplayer
	callasm FollowerMon_PlayCry
	@ TODO: Per location and nature based convos. Likely as a callasm
	msgbox gText_FollowerMon_Happy MSG_NORMAL
	callasm FollowerMon_RestoreStringVar1
	release
	end
