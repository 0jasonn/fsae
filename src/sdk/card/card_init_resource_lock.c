#include "sdk/card/card.h"

// Unlocks the CARD resource lock: no owner (-3), no nesting, no waiting threads.
#pragma opt_propagation off
void CARDi_InitResourceLock(void) {
    CardLock *lock = &cardi_common;

    lock->owner = -3;
    lock->count = 0;
    lock->level = 0;
    lock->queue.head = lock->queue.tail = 0;
}
