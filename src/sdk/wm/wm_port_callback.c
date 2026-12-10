#include "global.h"
#include "types.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/os_owner_info.h"
#include "sdk/wm/wm_system.h"
#include "sdk/wm/wm_datasharing.h"
#include "sdk/card/card_task.h"


// WM_SetPortCallback (0x0201f3c4): installs the receive callback and its argument for one WM port and, when a callback is set,
// calls it once with a "port initialised" notification (state 0x19). Returns the WMi_CheckInitialized error or 0.
s32 WM_SetPortCallback(u16 port, WmCallback callback, void *arg) {
    WmPortRecvCallback cb;
    u32 irq;
    s32 result;
    WmWork *work;

    if (callback != NULL) {
        MI_CpuFill8(&cb, 0, sizeof(cb));
        cb.apiid = 0x82;
        cb.errcode = 0;
        cb.state = 0x19;
        cb.port = port;
        cb.recvBuf = NULL;
        cb.data = NULL;
        cb.length = 0;
        cb.sequence = 0xffff;
        cb.sharing = (WmDataSharing *)arg;
        cb.aid = 0;
        OS_GetMacAddress(cb.macAddress);
    }
    irq = OS_DisableInterrupts();
    result = WMi_CheckInitialized();
    if (result != 0) {
        OS_RestoreInterrupts(irq);
        return result;
    }
    work = (WmWork *)WMi_GetWorkPointer();
    work->portCallbackTable[port] = callback;
    work->portCallbackArgument[port] = arg;
    if (callback != NULL) {
        cb.connectedAids = WM_GetConnectedAIDs();
        cb.myAid = WM_GetAID();
        callback(&cb);
    }
    OS_RestoreInterrupts(irq);
    return 0;
}
