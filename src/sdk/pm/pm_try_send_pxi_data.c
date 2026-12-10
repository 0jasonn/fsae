#include "sdk/pm/pm.h"
#include "sdk/os/os_interrupts.h"

// PMi_TryToSendPxiDataTillSuccess(words, count) (0x0201cafc): sends a block until the PM driver accepts it and the
// ARM7 reports success, polling with a spin wait in between.
// Built without loop invariant hoisting and common subexpression elimination (the ROM re-materialises nothing and keeps
// the callback, result address and mark in the register order of the source).
#pragma opt_loop_invariants off
#pragma opt_common_subs off
void PMi_TryToSendPxiDataTillSuccess(u32 *words, s32 count) {
    volatile u32 result;

    while (TRUE) {
        result = 0xffff0000;
        while (PMi_StartSendBlock(words, count, 0, (u32)PMi_DummyCallback, (u32)&result) != 0) {
            OS_SpinWaitSysCycles(0x51d23);
        }
        while (result == 0xffff0000) {
            OS_SpinWaitSysCycles(0x51d23);
        }
        if (result == 0) {
            return;
        }
        OS_SpinWaitSysCycles(0x51d23);
    }
}
#pragma opt_common_subs reset
#pragma opt_loop_invariants reset
