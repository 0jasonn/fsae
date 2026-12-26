#include "sdk/os/pair_block.h"
#include "global.h"
#include "types.h"
#include "sdk/os/pair_get_api.h"

// OS_GetTitleIdFromDeliverArg() (0x02019ccc): returns the 64-bit pair at the pointer in the block when bit 0 of its flags is set,
// otherwise 0.
u64 OS_GetTitleIdFromDeliverArg(void) {
    if (OSi_DeliverArgState.flags & 1) {
        return *(u64 *)OSi_DeliverArgState.pair;
    }
    return 0;
}
