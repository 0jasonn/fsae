#include "knife/comm/wm_work.h"
#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_callbacks_api.h"
#include "knife/comm/wireless_names.h"

// Knife::Comm::WirelessManager state update functions (plain names, self is the manager). The state machine is kept in
// WirelessManagerWork: state (0x1cc4), timer (0x1cd8, the step inside a state) and the controller flag (0x1cdc).


extern "C" void Knife_Comm_WirelessManager_callback_WM_PowerOffStep(void *result);
extern "C" void Knife_Comm_ChildInfo_cleanup(void *child);

// update_off2idle: powers the wireless hardware on, step by step (timer 1 starts WM_PowerOn).
extern "C" void Knife_Comm_WirelessManager_update_off2idle(void *self);
void Knife_Comm_WirelessManager_update_off2idle(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    u32 code;

    switch (w->stateStep) {
    case 0:
    case 2:
    case 4:
        break;
    case 1:
        code = WM_PowerOn((void *)Knife_Comm_WirelessManager_callback_WM_Enable);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmPowerOnName) != 0) {
            w->stateStep = 2;
        }
        break;
    case 3:
        w->state = 2;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    case 5:
        w->state = 0;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    }
}

// update_idle: refreshes the allowed channel mask.
extern "C" void Knife_Comm_WirelessManager_update_idle(void *self);
void Knife_Comm_WirelessManager_update_idle(void *self) {
    ((WirelessManagerWork *)self)->channelMask = WM_GetAllowedChannel();
}

// update_idle2off: powers the wireless hardware off, step by step (timer 1 starts WM_PowerOff, timer 3 WM_Disable).
extern "C" void Knife_Comm_WirelessManager_update_idle2off(void *self);
void Knife_Comm_WirelessManager_update_idle2off(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    u32 code;

    switch (w->stateStep) {
    case 0:
    case 2:
    case 4:
        break;
    case 1:
        code = WM_PowerOff((void *)Knife_Comm_WirelessManager_callback_WM_PowerOffStep);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmStatePowerOffName) != 0) {
            w->stateStep = 2;
        }
        break;
    case 3:
        code = WM_Disable((void *)Knife_Comm_WirelessManager_callback_WM_ResetStep);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmDisableName) != 0) {
            w->stateStep = 4;
        }
        break;
    case 5:
        w->state = 0;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    }
}
