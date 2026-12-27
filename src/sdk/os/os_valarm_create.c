#include "global.h"
#include "types.h"
#include "sdk/os/os_valarm.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_terminate.h"

// Clears a V-count alarm before its first use.
void OS_CreateVAlarm(OsVAlarm *alarm) {
    alarm->handler = NULL;
    alarm->tag = 0;
    alarm->finished = 0;
}

// Arms an alarm for line `vcount`; it fires in the next frame if that line has already passed.
void OS_SetVAlarm(OsVAlarm *alarm, s16 vcount, s16 delay, void (*handler)(void *), void *argument) {
    u32 irq;
    s32 currentLine;
    u32 frame;

    irq = OS_DisableInterrupts();
    if (alarm == NULL || alarm->handler != NULL) {
        OS_Terminate();
    }
    currentLine = *(volatile u16 *)0x04000006;
    frame = OSi_GetVFrame(currentLine);
    alarm->period = 0;
    alarm->frame = vcount <= currentLine ? frame + 1 : frame;
    alarm->vcount = vcount;
    alarm->delay = delay;
    alarm->handler = handler;
    alarm->argument = argument;
    alarm->canceled = 0;
    OSi_InsertVAlarm(alarm);
    OS_RestoreInterrupts(irq);
}
