#include "types.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_terminate.h"
#include "sdk/wm/wm_system.h"
#include "sdk/wm/wm_datasharing.h"
#include "sdk/wm/wm_sleep.h"

// Views of the callback results the ARM7 returns (TwlSDK WMCallback and its variants)
typedef struct WmCallbackHeader {
    u16 apiid;
    u16 errcode;
    u16 state; // apiid 0xe: the MP state
    u8 unk_06[2];
    void *recvBuf;
} WmCallbackHeader;

typedef struct WmStartParentCallback { // apiid 8
    u16 apiid;
    u16 errcode;
    u8 unk_04[4];
    u16 state;
    u8 macAddress[6];
    u16 aid;
    u16 ssidLength;
    u8 ssid[0x18];
    u16 parentSize;
    u16 childSize;
} WmStartParentCallback;

typedef struct WmStartConnectCallback { // apiid 0xc
    u16 apiid;
    u16 errcode;
    u8 unk_04[4];
    u16 state;
    u16 aid;
    u16 ssidLength;
    u8 unk_0e[2];
    u8 macAddress[6];
    u16 parentSize;
    u16 childSize;
} WmStartConnectCallback;

typedef struct WmPortSendCallback { // apiid 0x81
    u16 apiid;
    u8 unk_02[0x1a];
    WmCallback callback;
} WmPortSendCallback;

// Notification block handed to the port callbacks when a parent or child joins or leaves (0x44 bytes)
extern WmPortRecvCallback wmPortStateCallback;

// WmReceiveFifo (0x0201eedc): PXI receive callback of the WM library; dispatches the result
// block to the command or port callbacks and hands it back to the ARM7
void WmReceiveFifo(u32 tag, u32 data, s32 err) {
    WmWork *work = wmState.work;
    WmCallbackHeader *cb = (WmCallbackHeader *)data;
    if (err != 0) {
        return;
    }
    DC_InvalidateRange(work->fifo7to9, 0x100);
    if (work->scanOnlyFlag == 0) {
        DC_InvalidateRange(work->status, 0x800);
    }
    if ((u32 *)cb != work->fifo7to9) {
        DC_InvalidateRange(cb, 0x100);
    }
    if (cb->apiid >= 0x2c) {
        if (cb->apiid == 0x80) {
            if (cb->errcode == 0x13) {
                OS_Terminate();
            }
            WmCallback fn = work->callbackTable[0x2c];
            if (fn != NULL) {
                fn(cb);
            }
        } else if (cb->apiid == 0x82) {
            WmPortRecvCallback *recv = (WmPortRecvCallback *)cb;
            if (work->portCallbackTable[recv->port] != NULL) {
                recv->sharing = (WmDataSharing *)work->portCallbackArgument[recv->port];
                recv->connectedAids = work->connectedAids;
                DC_InvalidateRange(recv->recvBuf, ((u16 *)work->status)[0x72 / 2]);
                work->portCallbackTable[recv->port](recv);
            }
        } else if (cb->apiid == 0x81) {
            cb->apiid = 0xf;
            WmCallback fn = ((WmPortSendCallback *)cb)->callback;
            if (fn != NULL) {
                fn(cb);
            }
        }
    } else {
        if (cb->apiid == 0xe) {
            if ((cb->state == 0xb || cb->state == 0xc) && cb->errcode == 0) {
                DC_InvalidateRange(cb->recvBuf, ((u16 *)work->status)[0x72 / 2]);
            }
        }
        if (((cb->apiid == 4 || cb->apiid == 2) && cb->errcode == 0) || ((cb->apiid == 3 || cb->apiid == 0) && cb->errcode != 0)) {
            WMi_UnregisterSleepCallback();
        }
        if (cb->apiid == 2 && cb->errcode == 0) {
            WmCallback fn = work->callbackTable[cb->apiid];
            WM_Finish();
            if (fn == NULL) {
                return;
            }
            fn(cb);
            return;
        }
        {
            WmCallback fn = work->callbackTable[cb->apiid];
            if (fn != NULL) {
                fn(cb);
                if (wmState.initialized == 0) {
                    return;
                }
            }
        }
        if (cb->apiid == 8 || cb->apiid == 0xc) {
            u16 ssidLength;
            u16 state;
            u16 childSize;
            u8 *mac;
            u16 aid;
            u16 myAid;
            u8 *ssid;
            u16 parentSize;
            if (cb->apiid == 8) {
                WmStartParentCallback *p = (WmStartParentCallback *)cb;
                mac = p->macAddress;
                state = p->state;
                aid = p->aid;
                ssidLength = p->ssidLength;
                ssid = p->ssid;
                myAid = 0;
                parentSize = p->parentSize;
                childSize = p->childSize;
            } else if (cb->apiid == 0xc) {
                WmStartConnectCallback *c = (WmStartConnectCallback *)cb;
                state = c->state;
                myAid = c->aid;
                ssidLength = c->ssidLength;
                aid = 0;
                ssid = (u8 *)aid;
                mac = c->macAddress;
                parentSize = c->parentSize;
                childSize = c->childSize;
            }
            if (state == 7 || state == 9 || state == 0x1a) {
                u16 i;
                if (state == 7) {
                    work->connectedAids |= 1 << aid;
                } else {
                    work->connectedAids &= ~(1 << aid);
                }
                work->aid = myAid;
                MI_CpuFill8(&wmPortStateCallback, 0, 0x44);
                wmPortStateCallback.apiid = 0x82;
                wmPortStateCallback.errcode = 0;
                wmPortStateCallback.state = state;
                wmPortStateCallback.recvBuf = NULL;
                wmPortStateCallback.data = NULL;
                wmPortStateCallback.length = 0;
                wmPortStateCallback.aid = aid;
                wmPortStateCallback.myAid = myAid;
                wmPortStateCallback.connectedAids = work->connectedAids;
                wmPortStateCallback.sequence = 0xffff;
                wmPortStateCallback.ssidLength = ssidLength;
                MI_CpuCopy8(mac, wmPortStateCallback.macAddress, 6);
                if (ssid != NULL) {
                    MIi_CpuCopy16(ssid, wmPortStateCallback.ssid, 0x18);
                } else {
                    MIi_CpuClear16(0, wmPortStateCallback.ssid, 0x18);
                }
                wmPortStateCallback.maxSendSize = (myAid == 0) ? parentSize : childSize;
                wmPortStateCallback.maxRecvSize = (myAid == 0) ? childSize : parentSize;
                for (i = 0; i < 16; i++) {
                    wmPortStateCallback.port = i;
                    if (work->portCallbackTable[i] != NULL) {
                        wmPortStateCallback.sharing = (WmDataSharing *)work->portCallbackArgument[i];
                        work->portCallbackTable[i](&wmPortStateCallback);
                    }
                }
            }
        }
    }
    DC_InvalidateRange(work->fifo7to9, 0x100);
    WmClearFifoRecvFlag();
    if ((u32 *)cb != work->fifo7to9) {
        cb->apiid |= 0x8000;
        DC_StoreRange(cb, 0x100);
    }
}
