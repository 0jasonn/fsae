#ifndef SDK_FATFS_FATFS_GUARDED_CALLS_H
#define SDK_FATFS_FATFS_GUARDED_CALLS_H

// Thumb wrappers (0x0200de08-0x0200dedc) around the routines at 0x021876f4-0x02187720, which sit outside the ARM9 image.
// Each one calls Stub_ReturnOne first and terminates the system when it returns 0, then forwards its arguments.
// func_0200dea0 is declared in engine/functions.h (void *src, void *dst, u32 length).
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
void func_021876f4(u32 a, u32 b, u32 c);
void func_021876fc(u32 a);
void func_02187708(u32 a, u32 b, u32 c);
void func_0218770c(u32 a, u32 b);
void func_02187718(u32 a, u32 b, u32 c);
void func_0218771c(u32 a, u32 b);
void func_02187720(u32 a, u32 b, u32 c, u32 d);

void func_0200de08(u32 a, u32 b, u32 c);
void func_0200de28(u32 a, u32 b, u32 c, u32 d);
void func_0200de4c(u32 a);
void func_0200de64(u32 a, u32 b, u32 c);
void func_0200de84(u32 a, u32 b);
void func_0200dec0(u32 a, u32 b);
void func_0200dea0(void *src, void *dst, u32 length); // thumb helper (hash of the entropy data)
#ifdef __cplusplus
}
#endif

#endif
