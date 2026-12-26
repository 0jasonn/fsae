#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wireless_manager_methods.h"
#include "sdk/wm/wm_enable.h"

// Knife::Comm::WirelessManager, 0x02090ecc. Knife_Comm_WirelessManager_isCallPending (C++ linkage as declared in functions.h): the flag at 0x1cdc.

s32 Knife_Comm_WirelessManager_isCallPending(void *manager) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)manager;
    return wm->callPending;
}

// Knife::Comm::WirelessManager::turnOn / turnOff / reset (0x02090ed8..0x020912a4). Each runs with
// interrupts disabled (WmInterruptSection), rejects an unexpected state, performs the SDK call through
// handleResult, and moves to the next state.

// Knife::Comm::WirelessManager::turnOn(bool) (0x02090ed8)
BOOL Knife_Comm_WirelessManager_turnOn(void *self, BOOL on) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 0) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (OS_IsAvailableWireless() == 0) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_Enable(Knife_Comm_WirelessManager_callback_WM_EnableStep), 0, wmEnableName)) {
        return FALSE;
    }
    wm->state = 1;
    wm->stateStep = 0;
    wm->callPending = 1;
    wm->connectPhase = 0;
    return TRUE;
}

// Knife::Comm::WirelessManager::turnOff() (0x02090ff4)
BOOL Knife_Comm_WirelessManager_turnOff(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state < 2) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->state == 2) {
        if (!Knife_Comm_WirelessManager_handleResult(self, WM_PowerOff(Knife_Comm_WirelessManager_callback_WM_PowerOffStep), 0, wmPowerOffName)) {
            return FALSE;
        }
        wm->stateStep = 2;
    } else {
        if (wm->state == 8 || wm->state == 0xb) {
            WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing);
        }
        if (!Knife_Comm_WirelessManager_handleResult(self, WM_Reset(Knife_Comm_WirelessManager_callback_WM_Reset), 0, wmPowerResetName)) {
            return FALSE;
        }
        wm->stateStep = 0;
    }
    wm->callPending = 1;
    wm->state = 3;
    wm->connectPhase = 0;
    return TRUE;
}

// Knife::Comm::WirelessManager::reset() (0x02091184)
BOOL Knife_Comm_WirelessManager_reset(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state < 2) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->state == 8 || wm->state == 0xb) {
        WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing);
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_Reset(Knife_Comm_WirelessManager_callback_WM_Reset), 0, wmDisableResetName)) {
        return FALSE;
    }
    wm->state = 0xd;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}
