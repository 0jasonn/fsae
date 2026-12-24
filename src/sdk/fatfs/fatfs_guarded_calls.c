#include "global.h"
#include "types.h"
#include "sdk/os/ret_one_api.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fatfs/fatfs_guarded_calls.h"

// Thumb wrappers: each checks Stub_ReturnOne (terminates the system on 0) and then forwards its arguments to a routine
// outside the ARM9 image.
#pragma thumb on
void func_0200de08(u32 a, u32 b, u32 c) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_021876f4(a, b, c);
}
void func_0200de28(u32 a, u32 b, u32 c, u32 d) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_02187720(a, b, c, d);
}
void func_0200de4c(u32 a) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_021876fc(a);
}
void func_0200de64(u32 a, u32 b, u32 c) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_02187708(a, b, c);
}
void func_0200de84(u32 a, u32 b) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_0218770c(a, b);
}
void func_0200dea0(void *src, void *dst, u32 length) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_02187718((u32)src, (u32)dst, length);
}
void func_0200dec0(u32 a, u32 b) {
    if (Stub_ReturnOne() == 0) {
        OS_Terminate();
    }
    func_0218771c(a, b);
}
#pragma thumb off
