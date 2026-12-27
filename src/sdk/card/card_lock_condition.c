#include "sdk/card/card.h"
#include "sdk/os/cardbus_lock_api.h"

// Tries to take the card bus for lock ID *value; returns TRUE when it got it.
s32 CARDi_LockBusCondition(u16 *value) {
    return CardBus_Acquire(*value) == 0;
}
