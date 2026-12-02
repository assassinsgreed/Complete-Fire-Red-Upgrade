.text
.align 2
.thumb
.thumb_func

.include "../asm_defines.s"

@@ Hooks into the compiled B2W2 naming screen from automation/patches/8 (code at 0x8F80000+)
@@ The patch as distributed sits at 0x8C39040, inside CFRU's insert region (0x850000 onward, unchecked
@@ overwrite), so the shipped .ips is rebased: every self-pointer shifted by +0x346FC0. Its calls into
@@ vanilla are absolute pointers and its BLs are all internal, so nothing else needed fixing.
.global BWNamingScreen_DoNamingScreenHook
.global BWNamingScreen_LoadTemplateHook
.global BWNamingScreen_PrintTitleHook
.global BWNamingScreen_SentToPcHook
.global BWNamingScreen_WaitSentToPcState

.equ BW_DoNamingScreen, 0x08F815C8 | 1

@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@ The patch jumps to its DoNamingScreen with ldr r6/bx r6 at 0x809D954, before anything is saved,
@ so callers lost r6 (Oak's intro naming task reads its task id from r6 afterwards).
@ This hook runs after vanilla's prologue has saved r4-r8/lr, unwinds it, and tail-calls the
@ patch with every register and the stack arguments intact.
@	hook at 0x809D95C via r4
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BWNamingScreen_DoNamingScreenHook:
	pop {r4}		@ caller's r8
	mov r8, r4
	ldr r4, [sp, #0x10]	@ caller's lr
	mov lr, r4
	pop {r4-r7}
	add sp, #4		@ drop saved lr; sp now points at the stack arguments
	push {r4}
	ldr r4, =BW_DoNamingScreen
	mov r12, r4
	pop {r4}
	bx r12

@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@ template = sNamingScreenTemplates[templateNum]
@	hook at 0x8F80E20 via r3; r0 = data, r2 = templateNum
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BWNamingScreen_LoadTemplateHook:
	ldr r3, =sNamingScreenTemplates
	lsl r2, r2, #0x2
	ldr r3, [r3, r2]
	str r3, [r0, #0x20]
	ldr r2, =0x08F80E28 | 1
	bx r2

@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@ sNamingScreenTitlePrintingFuncs[templateNum]()
@	hook at 0x8F811C4 via r3; r2 = templateNum, r4/r5 live in the caller
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BWNamingScreen_PrintTitleHook:
	ldr r3, =sNamingScreenTitlePrintingFuncs
	lsl r2, r2, #0x2
	ldr r3, [r3, r2]
	bl bxr3
	ldr r3, =0x08F811CE | 1
	bx r3

@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@ A caught mon was nicknamed with a full party: show where it went.
@ Both this and the state handler below run inside the patch's main-state dispatcher, so they
@ finish with its epilogue (add sp, #0xC / pop {r4-r7, pc}).
@	hook at 0x8F81494 via r3
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BWNamingScreen_SentToPcHook:
	ldr r3, =NamingScreen_ShowSentToPcMessage
	bl bxr3
	add sp, #0xC
	pop {r4-r7, pc}

@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@	repointed into the dispatcher's jump table at 0x8F83394 (state 7), reached by mov pc
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
.align 2
BWNamingScreen_WaitSentToPcState:
	ldr r3, =NamingScreen_WaitSentToPcMessage
	bl bxr3
	add sp, #0xC
	pop {r4-r7, pc}

@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@	repointed into the dispatcher's jump table at 0x8F83380 (state 2, handle input) and
@	0x8F83388 (state 4, start page swap). The C function returning TRUE skips the patch's state
@	for this frame; otherwise the patch's state runs with r4 (its only live register) intact.
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
.global BWNamingScreen_HandleInputState
.global BWNamingScreen_StartPageSwapState

.align 2
BWNamingScreen_HandleInputState:
	ldr r3, =NamingScreen_PreHandleInput
	bl bxr3
	cmp r0, #0
	bne DispatcherReturn
	ldr r3, =0x08F8129A | 1
	bx r3

.align 2
BWNamingScreen_StartPageSwapState:
	ldr r3, =NamingScreen_PreStartPageSwap
	bl bxr3
	cmp r0, #0
	bne DispatcherReturn
	ldr r3, =0x08F8122C | 1
	bx r3

DispatcherReturn:
	add sp, #0xC
	pop {r4-r7, pc}

bxr3:
	bx r3

.align 2
.pool
