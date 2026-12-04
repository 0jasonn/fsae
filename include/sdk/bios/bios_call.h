#ifndef SDK_BIOS_BIOS_CALL_H
#define SDK_BIOS_BIOS_CALL_H

// Thumb wrappers around the BIOS software-interrupt calls (SVC). Arguments and results travel in r0-r3 exactly as the
// BIOS expects them, so these functions are written as assembly and have no meaningful C prototype beyond the name.
#include "types.h"

extern "C" {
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
}

#endif
