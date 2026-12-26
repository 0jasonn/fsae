// MATCHED (T2 round 20): OS_InitThread 0x02017714 (symbols.txt name OS_InitThread, reviewer renames to OS_InitThread; the symbol is extern "C"). Trick: the stack bottom is computed with an if/else so the subtraction of SDK_SYS_STACKSIZE happens right after the select.
// Header: OSi_CurrentThread declared in sdk/os/os_thread.h.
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
    osThreadState.curHolder = &OSi_CurrentThread;
    OSi_LauncherThread.priority = 0x10;
    OSi_LauncherThread.id = 0;
    OSi_LauncherThread.state = 1;
    OSi_LauncherThread.next = 0;
    OSi_LauncherThread.profiler = 0;
    osThreadState.list = &OSi_LauncherThread;
    osThreadState.current = &OSi_LauncherThread;
    sysStackSize = (s32)SDK_SYS_STACKSIZE;
    if (sysStackSize <= 0) {
        stackBottom = 0x2fe0a00 - sysStackSize;
    } else {
        stackBottom = (u32)&SDK_AUTOLOAD_DTCM_START + 0x3f80 - (u32)SDK_IRQ_STACKSIZE - sysStackSize;
    }
    irqStackTop = (u32)&SDK_AUTOLOAD_DTCM_START + 0x3f80 - (u32)SDK_IRQ_STACKSIZE;
    OSi_LauncherThread.stackTop = irqStackTop;
    OSi_LauncherThread.stackBottom = stackBottom;
    OSi_LauncherThread.stackWarning = 0;
    *(u32 *)(irqStackTop - 8) = 0xfddb597d;
    *(u32 *)OSi_LauncherThread.stackBottom = 0x7bf9dd5b;
    OSi_LauncherThread.joinQueue.tail = 0;
    OSi_LauncherThread.joinQueue.head = 0;
    osThreadState.needReschedule = 0;
    osThreadState.ready = 0;
    *(u32 *)0x2ffffa0 = (u32)&OSi_ThreadInfo;
    OS_SetSwitchThreadCallback(0);
    OS_CreateThread(&OSi_IdleThread, (void (*)(void *))Os_EnableIrqAndHalt, 0, OSi_IdleThreadStack + sizeof(OSi_IdleThreadStack), sizeof(OSi_IdleThreadStack),
                    0x1f);
    OSi_IdleThread.priority = 0x20;
    OSi_IdleThread.state = 1;
}
