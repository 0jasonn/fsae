#include "sdk/os/os_irq.h"
#include "global.h"
#include "types.h"
#include "sdk/os/os_sleep_api.h"
#include "sdk/os/os_alarm.h"
#include "sdk/os/os_thread.h"

// Sleeps the current thread for count milliseconds, using an alarm that wakes it.
void OS_Sleep(u32 count) {
    OsAlarm alarm;
    OsThread *waiter;
    u64 ticks;
    u32 irq;

    OS_CreateAlarm(&alarm);
    waiter = *osThreadState.curHolder;
    irq = OS_DisableInterrupts();
    ticks = ((u64)count * 0x82ea) >> 6;
    waiter->sleepAlarm = &alarm;
    OS_SetAlarm(&alarm, ticks, OSi_SleepAlarmCallback, &waiter);
    if (waiter != NULL) {
        do {
            OS_SleepThread(NULL);
        } while (waiter != NULL);
    }
    OS_RestoreInterrupts(irq);
}
