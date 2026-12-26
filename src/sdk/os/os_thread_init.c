// MATCHED (T2 round 20): OS_InitThread 0x02017714 (symbols.txt name OS_InitThread, reviewer renames to OS_InitThread; the symbol is extern "C"). Trick: the stack bottom is computed with an if/else so the subtraction of SDK_SYS_STACKSIZE happens right after the select.
// Header: data_0212993c declared in sdk/os/os_thread.h.
#include "sdk/os/os_thread.h"
#include "sdk/os/os_arena.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_switch_api.h"
#include "sdk/os/irqcount_api.h"
#include "sdk/os/os_irq_state.h"
#include "sdk/os/os_init.h"

void OS_InitThread(void) {
    s32 sysStackSize;
    u32 irqStackTop;
    u32 stackBottom;

    if (osThreadState.initialized != 0) {
        return;
    }
    osThreadState.initialized = 1;
    osThreadState.curHolder = &data_0212993c;
    data_02129a08.priority = 0x10;
    data_02129a08.id = 0;
    data_02129a08.state = 1;
    data_02129a08.next = 0;
    data_02129a08.unk_74 = 0;
    osThreadState.list = &data_02129a08;
    osThreadState.current = &data_02129a08;
    sysStackSize = (s32)SDK_SYS_STACKSIZE;
    if (sysStackSize <= 0) {
        stackBottom = 0x2fe0a00 - sysStackSize;
    } else {
        stackBottom = (u32)&SDK_AUTOLOAD_DTCM_START + 0x3f80 - (u32)SDK_IRQ_STACKSIZE - sysStackSize;
    }
    irqStackTop = (u32)&SDK_AUTOLOAD_DTCM_START + 0x3f80 - (u32)SDK_IRQ_STACKSIZE;
    data_02129a08.stackTop = irqStackTop;
    data_02129a08.stackBottom = stackBottom;
    data_02129a08.stackWarning = 0;
    *(u32 *)(irqStackTop - 8) = 0xfddb597d;
    *(u32 *)data_02129a08.stackBottom = 0x7bf9dd5b;
    data_02129a08.joinQueue.tail = 0;
    data_02129a08.joinQueue.head = 0;
    osThreadState.needReschedule = 0;
    osThreadState.ready = 0;
    *(u32 *)0x2ffffa0 = (u32)&OSi_ThreadInfo;
    OS_SetSwitchThreadCallback(0);
    OS_CreateThread(&data_02129948, (void (*)(void *))Os_EnableIrqAndHalt, 0, OSi_IdleThreadStack + sizeof(OSi_IdleThreadStack), sizeof(OSi_IdleThreadStack),
                    0x1f);
    data_02129948.priority = 0x20;
    data_02129948.state = 1;
}
