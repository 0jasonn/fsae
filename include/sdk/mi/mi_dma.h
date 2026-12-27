#ifndef SDK_MI_MI_DMA_H
#define SDK_MI_MI_DMA_H

// TwlSDK MI DMA: channel registers at 0x040000b0 + 12 * dmaNo (source, destination, control). The Copy/Fill calls wait
// for the channel, program it through MIi_DmaSetParameters and (except the Async ones) wait for the end. flag selects the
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
void MI_StopAllDma(void); // stops DMA channels 0-3
void MIi_CardDmaCopy32(u32 dmaNo, const void *src, void *dest, u32 size);
void MI_Init(void);
// MIi_DmaSetParameters is in the ITCM, the NDMA functions are in the ARM9i binary.
void MI_StopDma(u32 dmaNo);
void MIi_DmaSetParameters(u32 dmaNo, u32 src, u32 dest, u32 control, u32 mode); // ITCM: programs one DMA channel
void MI_WaitNDma(u32 dmaNo); // ARM9 external entry at 0x0218947c
void MI_NDmaCopy(u32 dmaNo, const void *src, void *dst, u32 size); // ARM9 external entry at 0x021893a0
void MI_NDmaCopyAsync(u32 dmaNo, const void *src, void *dst, u32 size, void *callback, void *arg); // 0x021893f8
void MI_InitNDma(void);    // ARM9 external helper outside the linked image (called by MI_Init)
void MI_NDmaFill(u32 channel, void *dest, u32 data, u32 size); // ARM9 external NDMA fill, outside the linked image (called by GX_Init)
void MIi_InitWramManager_arm9i(void);
#ifdef __cplusplus
}
#endif

// src/sdk/mi/region_check.c
#ifdef __cplusplus
extern "C"
#endif
void Region_CheckNotIoOrRom(u32 flags, u32 addr, u32 len, u32 dir);

#endif
