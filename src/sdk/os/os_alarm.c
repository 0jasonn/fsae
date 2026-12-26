#include "global.h"
#include "types.h"
#include "sdk/os/os_alarm.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_tick.h"
#include "sdk/os/engine_halfc_api.h"
#include "sdk/os/os_terminate.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_irq_state.h"

// OS alarms: the hardware timer set-up (OSi_SetTimer), the queue state flag, alarm creation, insertion into the alarm
// queue, OS_SetAlarm, the timer interrupt handler and the timer re-arming (OSi_ArrangeTimer).

void OSi_SetTimer(OsAlarm *alarm) {
    s64 remaining;
    u16 reload;

    u64 now = OS_GetTick();
    reload = 0;
    *(volatile u16 *)0x04000106 = 0;
    remaining = (s64)(alarm->fire - now);
    OSi_EnterTimerCallback(1, (void (*)(void *))OSi_AlarmHandler, NULL);
    if (remaining < 0) {
        reload = 0xfffe;
    } else if (remaining < 0x10000) {
        reload = (u16)~(u32)remaining;
    }
    *(volatile u16 *)0x04000104 = reload;
    *(volatile u16 *)0x04000106 = 0xc1;
    OS_EnableIrqMask(0x10);
}

// Returns the initialised flag of the alarm queue (OSi_AlarmQueue).

u16 OS_IsAlarmAvailable(void) {
    return OSi_AlarmQueue.initialised;
}

void OS_CreateAlarm(OsAlarm *alarm) {
    alarm->handler = NULL;
    alarm->tag = 0;
}

void OSi_InsertAlarm(void *alarmArg, u64 fire) {
    OsAlarm *alarm = (OsAlarm *)alarmArg;
    OsAlarm *next;
    OsAlarm *prev;
    u64 now;
    u64 count;

    if (alarm->period != 0) {
        now = OS_GetTick();
        fire = alarm->start;
        if (fire < now) {
            count = (now - fire) / alarm->period + 1;
            fire += alarm->period * count;
        }
    }
    alarm->fire = fire;
    for (next = OSi_AlarmQueue.head; next != NULL; next = next->next) {
        if ((s64)(fire - next->fire) < 0) {
            alarm->prev = next->prev;
            next->prev = alarm;
            alarm->next = next;
            prev = alarm->prev;
            if (prev != NULL) {
                prev->next = alarm;
                return;
            }
            OSi_AlarmQueue.head = alarm;
            OSi_SetTimer(alarm);
            return;
        }
    }
    alarm->next = NULL;
    prev = OSi_AlarmQueue.tail;
    OSi_AlarmQueue.tail = alarm;
    alarm->prev = prev;
    if (prev != NULL) {
        prev->next = alarm;
        return;
    }
    OSi_AlarmQueue.tail = alarm;
    OSi_AlarmQueue.head = alarm;
    OSi_SetTimer(alarm);
}

// Provisional interpretation: this arms an opaque alarm record. At 0x0201918c,
// +0 is checked and then receives the handler, +4 receives its argument, and
// +0x1c/+0x20 are cleared. The adjacent timer handler at 0x02019208 calls the
// handler at +0 with the argument at +4. This entry saves r1/r2 as low/high delay
// words, r3 as the handler, and the final argument from [sp+0x18], matching a
// CW ABI u64 second parameter.
void OS_SetAlarm(OsAlarm *alarm, u64 delay, void *callback, void *arg) {
    u8 *bytes = (u8 *)alarm;
    u32 irq;
    u64 fire;

    if (alarm == NULL || *(void **)bytes != NULL) {
        OS_Terminate();
    }
    irq = OS_DisableInterrupts();
    *(u32 *)(bytes + 0x1c) = 0;
    *(u32 *)(bytes + 0x20) = 0;
    *(void **)(bytes + 0) = callback;
    *(void **)(bytes + 4) = arg;
    fire = OS_GetTick() + delay;
    OSi_InsertAlarm(alarm, fire);
    OS_RestoreInterrupts(irq);
}

// Timer interrupt handler: runs OSi_ArrangeTimer (hand-written ARM in the SDK).
asm void OSi_AlarmHandler(void) {
    nofralloc
    stmdb sp!, {r0, lr}
    bl OSi_ArrangeTimer
    ldmia sp!, {r0, lr}
    bx lr
}

// Timer interrupt body: pops the expired alarm, runs its handler and re-queues it if periodic.
void OSi_ArrangeTimer(void) {
    OsAlarm *alarm;
    OsAlarm *next;
    void (*handler)(void *);
    u64 now;

    *(volatile u16 *)0x04000106 = 0;
    OS_DisableIrqMask(0x10);
    OS_IRQ_CHECK_FLAG |= 0x10;
    now = OS_GetTick();
    alarm = OSi_AlarmQueue.head;
    if (alarm == NULL) {
        return;
    }
    if (now < alarm->fire) {
        OSi_SetTimer(alarm);
        return;
    }
    next = alarm->next;
    OSi_AlarmQueue.head = next;
    if (next == NULL) {
        OSi_AlarmQueue.tail = NULL;
    } else {
        next->prev = NULL;
    }
    handler = alarm->handler;
    if (alarm->period == 0) {
        alarm->handler = NULL;
    }
    if (handler != NULL) {
        handler(alarm->argument);
    }
    if (alarm->period != 0) {
        alarm->handler = handler;
        OSi_InsertAlarm(alarm, 0);
    }
    if (OSi_AlarmQueue.head != NULL) {
        OSi_SetTimer(OSi_AlarmQueue.head);
    }
}
