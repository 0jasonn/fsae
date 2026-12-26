#include "global.h"
#include "types.h"
#include "sdk/pxi/pxi_fifo.h"
#include "sdk/rtc/rtc.h"
#include "sdk/card/card_task.h"

// RTC_Init() (0x0201a354): one-time setup, then waits until the ARM7 side has its RTC callback ready and installs ours.
void RTC_Init(void) {
    if (rtcWork.initialized != 0) {
        return;
    }
    rtcWork.initialized = 1;
    rtcWork.busy = 0;
    rtcWork.callback = NULL;
    rtcWork.alarmCallback = 0;
    rtcWork.timeBuffer = NULL;
    rtcWork.secondBuffer = 0;
    PXI_Init();
    while (!PXI_IsCallbackReady(5, 1)) {
    }
    PXI_SetFifoRecvCallback(5, RtcCommonCallback);
}

// RTC_GetTimeAsync(time, callback, callbackArg) (0x0201a3c0): returns 0 when the request was sent, 1 when another request
// is running and 3 when the PXI send failed.
s32 RTC_GetTimeAsync(void *time, RtcCallback callback, void *callbackArg) {
    u32 savedIrq = OS_DisableInterrupts();

    if (rtcWork.busy != 0) {
        OS_RestoreInterrupts(savedIrq);
        return 1;
    }
    rtcWork.busy = 1;
    OS_RestoreInterrupts(savedIrq);
    rtcWork.command = 1;
    rtcWork.stage = 0;
    rtcWork.timeBuffer = time;
    rtcWork.callback = callback;
    rtcWork.callbackArg = callbackArg;
    if (RTCi_ReadRawTimeAsync() != 0) {
        return 0;
    }
    rtcWork.busy = 0;
    return 3;
}

// RTC_GetTime(time) (0x0201a430): synchronous wrapper around RTC_GetTimeAsync.
s32 RTC_GetTime(void *time) {
    s32 result = RTC_GetTimeAsync(time, RtcGetResultCallback, NULL);

    rtcWork.result = result;
    if (result == 0) {
        RTCi_WaitBusy();
    }
    return rtcWork.result;
}
