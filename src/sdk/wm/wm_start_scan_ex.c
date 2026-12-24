#include "global.h"
#include "types.h"
#include "sdk/wm/wm_system.h"
#include "sdk/wm/wm_standard.h"
#include "sdk/mi/mi_memory.h"

// WM_StartScanEx(callback, scan) (0x0201fbc8): validates the scan settings and sends WM_StartScanEx (command 0x26)
// directly. Returns 6 for bad settings. The const parameter lets the compiler load all fields before the stores.
s32 WM_StartScanEx(void *callback, const WmScanExParam *scan) {
    WmStartScanExReq request;
    s32 result = WMi_CheckStateEx(3, 2, 3, 5);

    if (result != 0) {
        return result;
    }
    if (WMi_CheckEnableFlag() == 0) {
        return 4;
    }
    if (scan == NULL) {
        return 6;
    }
    if (scan->scanBuf == NULL) {
        return 6;
    }
    if (scan->scanBufSize > 0x400) {
        return 6;
    }
    if (scan->ssidLength > 0x20) {
        return 6;
    }
    if (scan->scanType != 0 && scan->scanType != 1 && scan->scanType != 2 && scan->scanType != 3) {
        return 6;
    }
    if (scan->scanType == 2 || scan->scanType == 3) {
        if (scan->ssidMatchLength > 0x20) {
            return 6;
        }
    }
    WMi_SetCallbackTable(0x26, (WmCallback)callback);
    request.apiId = 0x26;
    request.channelList = scan->channelList;
    request.scanBuf = scan->scanBuf;
    request.scanBufSize = scan->scanBufSize;
    request.maxChannelTime = scan->maxChannelTime;
    MI_CpuCopy8(scan->bssid, request.bssid, 6);
    request.scanType = scan->scanType;
    request.ssidMatchLength = scan->ssidMatchLength;
    request.ssidLength = scan->ssidLength;
    MI_CpuCopy8(scan->ssid, request.ssid, 0x20);
    result = WMi_SendCommandDirect((u16 *)&request, 0x3c);
    if (result == 0) {
        result = 2;
    }
    return result;
}
