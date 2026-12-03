#include "sdk/card/card.h"
#include "sdk/os/cardbus_lock_api.h"

extern "C" s32 CARDi_LockBusCondition(u16 *value) {
    return CardBus_Acquire(*value) == 0;
}
