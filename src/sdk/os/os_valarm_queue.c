#include "global.h"
#include "types.h"
#include "sdk/os/os_valarm.h"
#include "sdk/os/os_irq.h"
#include "sdk/os/os_irq_state.h"
#include "sdk/gx/gx.h"

void OS_InitVAlarm(void) {
    if (OSi_VAlarmQueue.initialised != 0) {
        return;
    }
    OSi_VAlarmQueue.initialised = 1;
    OSi_VAlarmQueue.head = NULL;
    OSi_VAlarmQueue.tail = NULL;
    OS_DisableIrqMask(4);
    OSi_VAlarmQueue.frame = 0;
    OSi_VAlarmQueue.lastVCount = 0;
}

void OSi_InsertVAlarm(OsVAlarm *alarm) {
    OsVAlarm *next;
    OsVAlarm *prev;

    for (next = OSi_VAlarmQueue.head; next != NULL; next = next->next) {
        if (next->frame >= alarm->frame && (next->frame != alarm->frame || next->vcount > alarm->vcount)) {
            prev = next->prev;
            alarm->prev = prev;
            alarm->next = next;
            next->prev = alarm;
            if (prev != NULL) {
                prev->next = alarm;
                return;
            }
            OSi_VAlarmQueue.head = alarm;
            OSi_SetNextVAlarm(alarm);
            return;
        }
    }
    OSi_AppendVAlarm(alarm);
}

void OSi_AppendVAlarm(OsVAlarm *alarm) {
    OsVAlarm *tail;

    tail = OSi_VAlarmQueue.tail;
    alarm->prev = tail;
    alarm->next = NULL;
    OSi_VAlarmQueue.tail = alarm;
    if (tail != NULL) {
        tail->next = alarm;
        return;
    }
    OSi_VAlarmQueue.head = alarm;
    OSi_SetNextVAlarm(alarm);
}

void OSi_DetachVAlarm(OsVAlarm *alarm) {
    OsVAlarm *prev;
    OsVAlarm *next;

    if (alarm == NULL) {
        return;
    }
    next = alarm->next;
    prev = alarm->prev;
    if (next != NULL) {
        next->prev = prev;
    } else {
        OSi_VAlarmQueue.tail = prev;
    }
    if (prev != NULL) {
        prev->next = next;
    } else {
        OSi_VAlarmQueue.head = next;
    }
}
