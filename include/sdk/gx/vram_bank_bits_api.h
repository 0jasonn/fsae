#ifndef SDK_GX_VRAM_BANK_BITS_API_H
#define SDK_GX_VRAM_BANK_BITS_API_H

// Functions defined in src/sdk/gx/vram_bank_bits*.cpp: set the sub BG (B) / sub OBJ (C) extended palette banks.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void GX_SetBankForSubBGExtPltt(u32 mask);
void GX_SetBankForSubOBJExtPltt(u32 mask);
#ifdef __cplusplus
}
#endif

#endif
