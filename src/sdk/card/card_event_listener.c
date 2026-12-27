#include "sdk/card/card.h"
#include "sdk/os/os_event.h"
#include "sdk/os/os_valarm.h"

// Calls the lock function of a CardLockEvent: signals the event when it succeeds, otherwise sets the V-blank alarm to
// call this again.
void CARDi_PollLockByVAlarm(void *event) {
    CardLockEvent *listener = (CardLockEvent *)event;
    if (listener->fn(listener->arg)) {
        OS_SignalEvent(&listener->event, 1);
    } else {
        OS_SetVAlarm(&listener->alarm, 192, 263, CARDi_PollLockByVAlarm, listener);
    }
}
