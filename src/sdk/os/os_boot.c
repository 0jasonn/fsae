#include "global.h"
#include "types.h"
#include "sdk/os/os_boot.h"

// Returns the boot type from the boot information block.
u32 OS_GetBootType(void) {
    return *(u16 *)OS_GetBootInfo();
}

// Returns the address of the boot information block.
void *OS_GetBootInfo(void) {
    return (void *)0x02fffc40;
}
