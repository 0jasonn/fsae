#include "global.h"
#include "types.h"
#include "sdk/os/pair_block.h"

// Clears the deliver argument state flags.
void OS_SetDeliverArgStateInvalid(void) {
    OSi_DeliverArgState.flags = 0;
}
