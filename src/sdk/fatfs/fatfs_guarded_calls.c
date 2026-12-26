#include "global.h"
#include "types.h"
#include "sdk/os/ret_one_api.h"
#include "sdk/os/os_terminate.h"
#include "sdk/fatfs/fatfs_guarded_calls.h"

// Thumb wrappers: each checks OS_IsRunOnTwl (terminates the system on 0) and then forwards its arguments to a routine
// outside the ARM9 image.
#pragma thumb on
void SVC_InitSignHeap(u32 a, u32 b, u32 c) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_InitSignHeap(a, b, c);
}
void SVC_DecryptSign(u32 a, u32 b, u32 c, u32 d) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    func_02187720(a, b, c, d);
}
void SVC_SHA1Init(u32 a) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_SHA1Init(a);
}
void SVC_SHA1Update(u32 a, u32 b, u32 c) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_SHA1Update(a, b, c);
}
void SVC_SHA1GetHash(u32 a, u32 b) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_SHA1GetHash(a, b);
}
void SVC_CalcSHA1(void *src, void *dst, u32 length) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_CalcSHA1((u32)src, (u32)dst, length);
}
void SVC_CompareSHA1(u32 a, u32 b) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_CompareSHA1(a, b);
}
#pragma thumb off
