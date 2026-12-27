#ifndef SDK_WM_WM_STARTMP_H
#define SDK_WM_WM_STARTMP_H

#include "types.h"

// Parameters of WMi_StartMP
typedef struct WmMpParam {
    u32 mask;            // 0x00: which of the fields are set (3: both frequencies; the field names are guesses)
    u16 minFrequency;    // 0x04
    u16 frequency;       // 0x06
    u32 unk_08[2];
} WmMpParam;

#ifdef __cplusplus
extern "C" {
#endif
s32 WM_StartMP(void *callback, void *recvBuf, u16 recvSize, void *sendBuf, u16 sendSize, u16 frequency);
s32 WMi_StartMP(void *callback, void *recvBuf, u16 recvBufSize, void *sendBuf, u16 sendBufSize, void *param);
#ifdef __cplusplus
}
#endif

#endif
