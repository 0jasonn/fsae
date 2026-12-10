#ifndef SDK_BIOS_BIOS_CALL_H
#define SDK_BIOS_BIOS_CALL_H

// Thumb wrappers around the BIOS software-interrupt calls (SVC). Arguments and results travel in r0-r3 exactly as the
// BIOS expects them, so these functions are written as assembly and have no meaningful C prototype beyond the name.
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
void SoftReset(void);
void IntrWait(void);
void VBlankIntrWait(void);
void Halt(void);
void Div(void);
void Mod(void);
void Sqrt(void);
void CpuSet(void);
void CpuFastSet(void);
void IsDebugger(void);
void BitUnPack(void);
void LZ77UnCompReadNormalWrite8bit(void);
void LZ77UnCompReadByCallbackWrite16bit(void);
void HuffUnCompReadByCallback(void);
void RLUnCompReadNormalWrite8bit(void);
void RLUnCompReadByCallbackWrite16bit(void);
void WaitByLoop(u32 count);
u16 GetCRC16(u16 crc, const void *data, u32 size);
#ifdef __cplusplus
}
#endif

#endif
