#include "sdk/wm/wm_startmp.h"
#include "sdk/mi/mi_memory.h"

// WM_StartMP (0x020200c0): fills the MP parameter block and starts the MP session.
s32 WM_StartMP(void *callback, void *recvBuf, u16 recvSize, void *sendBuf, u16 sendSize, u16 frequency) {
    WmMpParam param;

    MIi_CpuClear32(0, &param, sizeof(param));
    param.minFrequency = frequency;
    param.frequency = frequency;
    param.mask = 3;
    return WMi_StartMP(callback, recvBuf, recvSize, sendBuf, sendSize, &param);
}
