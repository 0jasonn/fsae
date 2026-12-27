#include "global.h"
#include "types.h"
#include "sdk/os/os_tick.h"

// Returns the low 16 bits of the tick (the timer 0 counter).
u16 OS_GetTickLo(void) {
    return *(volatile u16 *)0x04000100;
}
