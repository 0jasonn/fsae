#include "global.h"
#include "types.h"
#include "sdk/os/pair_block.h"

void OS_SetDeliverArgStateInvalid(void) {
    OSi_DeliverArgState.flags = 0;
}
