#ifndef SDK_GX_VRAMBANK_API_H
#define SDK_GX_VRAMBANK_API_H

// Functions defined in src/sdk/gx/vrambank*.cpp: each resets the bank record of one use (TwlSDK GX_ResetBankFor*)
// and returns the banks it held.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 GX_ResetBankForBGExtPltt(void); // main BG extended palette
u32 GX_ResetBankForOBJExtPltt(void); // main OBJ extended palette
u32 GX_ResetBankForTex(void);     // texture
u32 GX_ResetBankForTexPltt(void);     // texture palette
u32 GX_ResetBankForSubBGExtPltt(void);  // sub BG extended palette
u32 GX_ResetBankForSubOBJExtPltt(void);  // sub OBJ extended palette
#ifdef __cplusplus
}
#endif

#endif
