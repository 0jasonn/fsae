#include "sdk/card/card.h"
#include "sdk/card/card_task.h"
#include "sdk/os/os_irq.h"

// Head of the CARD event listener list (.bss 0x0217e000, referenced only by this function). It has to be defined in
// this file: the ROM has two literal pool entries for it.
CardEventListener *cardEventListeners;

// Calls every listener with (event, arg). A listener may remove itself from the list in its callback.
void CARDi_NotifyEvent(u32 event, u32 arg) {
    u32 state;
    CardEventListener **link;
    CardEventListener *node;

    state = OS_DisableInterrupts();
    node = cardEventListeners;
    link = &cardEventListeners;
    while (node != 0) {
        if (node->callback != 0) {
            node->callback(node->arg, event, arg);
        }
        if (*link == node) {
            link = &(*link)->next;
        }
        node = *link;
    }
    OS_RestoreInterrupts(state);
}
