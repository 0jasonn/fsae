#ifndef SDK_FATFS_FATFS_GUARDED_CALLS_H
#define SDK_FATFS_FATFS_GUARDED_CALLS_H

// Thumb wrappers (0x0200de08-0x0200dedc) around the routines at 0x021876f4-0x02187720, which sit outside the ARM9 image.
// Each one calls OS_IsRunOnTwl first and terminates the system when it returns 0, then forwards its arguments.
// SVC_CalcSHA1 is declared in engine/functions.h (void *src, void *dst, u32 length).
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
void SVCi_InitSignHeap(u32 a, u32 b, u32 c);
void SVCi_SHA1Init(u32 a);
void SVCi_SHA1Update(u32 a, u32 b, u32 c);
void SVCi_SHA1GetHash(u32 a, u32 b);
void SVCi_CalcSHA1(u32 a, u32 b, u32 c);
void SVCi_CompareSHA1(u32 a, u32 b);
// Probably SVCi_DecryptSign. ARM9i import: tools/thumb_imports.py needs the func_ name with the address.
void func_02187720(u32 a, u32 b, u32 c, u32 d);

void SVC_InitSignHeap(u32 a, u32 b, u32 c);
void SVC_DecryptSign(u32 a, u32 b, u32 c, u32 d);
void SVC_SHA1Init(u32 a);
void SVC_SHA1Update(u32 a, u32 b, u32 c);
void SVC_SHA1GetHash(u32 a, u32 b);
void SVC_CompareSHA1(u32 a, u32 b);
void SVC_CalcSHA1(void *src, void *dst, u32 length); // thumb helper (hash of the entropy data)
#ifdef __cplusplus
}
#endif

#endif
