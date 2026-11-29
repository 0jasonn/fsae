#include "global.h"
#include "types.h"
#include "engine/functions.h"
#include "sdk/os/ret_one_api.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fatfs/fatfs_guarded_calls.h"

// Thumb wrappers: each checks Stub_ReturnOne (terminates the system on 0) and then forwards its arguments to a routine
// outside the ARM9 image.
#pragma thumb on
extern "C" {
void func_0200de08(u32 a, u32 b, u32 c) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_021876f4(a, b, c);
}
}
#pragma thumb off
