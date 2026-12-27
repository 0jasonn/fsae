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
// Forwards to the signature decryption routine outside the ARM9 image; terminates the system if not on TWL.
void SVC_DecryptSign(u32 a, u32 b, u32 c, u32 d) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    func_02187720(a, b, c, d);
}
// Starts a SHA-1 context (TWL only).
void SVC_SHA1Init(u32 a) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_SHA1Init(a);
}
// Adds data to a SHA-1 context (TWL only).
void SVC_SHA1Update(u32 a, u32 b, u32 c) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_SHA1Update(a, b, c);
}
// Finishes a SHA-1 context and writes the hash (TWL only).
void SVC_SHA1GetHash(u32 a, u32 b) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_SHA1GetHash(a, b);
}
// Writes the SHA-1 hash of length bytes at src to dst (TWL only).
void SVC_CalcSHA1(void *src, void *dst, u32 length) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_CalcSHA1((u32)src, (u32)dst, length);
}
// Compares two SHA-1 hashes (TWL only).
void SVC_CompareSHA1(u32 a, u32 b) {
    if (OS_IsRunOnTwl() == 0) {
        OS_Terminate();
    }
    SVCi_CompareSHA1(a, b);
}
#pragma thumb off
