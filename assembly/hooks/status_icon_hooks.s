.thumb
.text
.align 2

.include "../asm_defines.s"

@Hook at 0x80499F0 with r0, in UpdateStatusIconInHealthbox's poison branch: r4 = status1, r7 = battler
ToxicStatusIconHook:
	mov r0, #0x80 @STATUS1_TOXIC_POISON
	tst r0, r4
	bne ToxicStatusIconHook_Toxic
	mov r0, #21 @HEALTHBOX_GFX_STATUS_PSN_BATTLER0
	mov r1, r7
	ldr r2, =0x8049BE4 | 1 @GetStatusIconForBattlerId
	bl ToxicStatusIconHook_bxr2
	ldr r1, =0x80499F8 | 1
	bx r1

ToxicStatusIconHook_Toxic:
	mov r0, r7
	bl GetToxicStatusIconGfx
	mov r6, r0
	ldr r1, =0x8049A02 | 1 @PAL_STATUS_PSN, then draw
	bx r1

ToxicStatusIconHook_bxr2:
	bx r2

.pool

@Hook at 0x81208BE with r1, in GetMonAilment (party menu icon), r0 = status
PartyToxicAilmentHook:
	bl GetMonPrimaryAilmentsWithToxic
	cmp r0, #0
	ldr r1, =0x81208C8 | 1 @bne to return it, else Pokerus check
	bx r1

@Hook at 0x8138C80 with r0, in the summary screen's StatusToAilment, r4 = status
SummaryToxicAilmentHook:
	mov r0, r4
	bl GetMonPrimaryAilmentsWithToxic
	cmp r0, #0
	beq SummaryToxicAilmentHook_None
	ldr r1, =0x8138CD2 | 1 @return r0
	bx r1

SummaryToxicAilmentHook_None:
	ldr r1, =0x8138CBC | 1 @Pokerus check
	bx r1

.pool
