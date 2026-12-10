#ifndef SDK_MI_MI_DMA_H
#define SDK_MI_MI_DMA_H

// TwlSDK MI DMA: channel registers at 0x040000b0 + 12 * dmaNo (source, destination, control). The Copy/Fill calls wait
// for the channel, program it through func_01ff8020 and (except the Async ones) wait for the end. flag selects the
// immediate-start variant.
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
void MIi_DmaFill32(u32 dmaNo, void *dest, u32 data, u32 size, u32 flag);
void MIi_DmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size, u32 flag);
void MIi_DmaCopy16(u32 dmaNo, const void *src, void *dest, u32 size, u32 flag);
void MIi_DmaCopy32Async(u32 dmaNo, const void *src, void *dest, u32 size, void (*callback)(void *), void *argument,
                        u32 flag);
void MI_WaitDma(u32 dmaNo);
void MI_HBlankDmaCopy16(u32 dmaNo, const void *src, void *dest, u32 size);
void OS_StopTimer64(void); // stops DMA channels 0-3 (dsd name)
void MIi_CardDmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size);
void MI_Init(void);
// Not decompiled yet.
void MI_StopDma(u32 dmaNo);
void func_01ff8020(u32 dmaNo, u32 src, u32 dest, u32 control, u32 mode); // ITCM: programs one DMA channel
void DmaWaitFast(u32 dmaNo); // ARM9 external entry at 0x0218947c
void DmaCopy32Fast(u32 dmaNo, const void *src, void *dst, u32 size); // ARM9 external entry at 0x021893a0
void DmaCopy32AsyncFast(u32 dmaNo, const void *src, void *dst, u32 size, void *callback, void *arg); // 0x021893f8
void func_02189338(void);    // ARM9 external helper outside the linked image (called by MI_Init)
void func_02189350(u32 channel, void *dest, u32 data, u32 size); // ARM9 external NDMA fill, outside the linked image (called by GX_Init)
void func_02189868(void);
#ifdef __cplusplus
}
#endif

// src/sdk/mi/region_check.c
#ifdef __cplusplus
extern "C"
#endif
void Region_CheckNotIoOrRom(u32 flags, u32 addr, u32 len, u32 dir);

#endif
