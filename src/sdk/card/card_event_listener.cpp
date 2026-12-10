#include "sdk/card/card.h"
#include "sdk/os/os_event.h"
#include "sdk/os/os_valarm.h"

void CARDi_PeekEventListener(void *event) {
    CardLockEvent *listener = (CardLockEvent *)event;
    if (listener->fn(listener->arg)) {
        OS_SignalEvent(&listener->event, 1);
    } else {
        func_02019434(&listener->alarm, 192, 263, CARDi_PeekEventListener, listener);
    }
}
