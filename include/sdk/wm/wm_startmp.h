#ifndef SDK_WM_WM_STARTMP_H
#define SDK_WM_WM_STARTMP_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
s32 WM_StartMP(void *callback, void *recvBuf, u16 recvSize, void *sendBuf, u16 sendSize, u16 frequency);
s32 func_0201ff40(void *callback, void *recvBuf, u16 recvBufSize, void *sendBuf, u16 sendBufSize, void *param);
#ifdef __cplusplus
}
#endif

#endif
