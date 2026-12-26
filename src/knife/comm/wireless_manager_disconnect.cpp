#include "knife/comm/wireless_manager_methods.h"
#include "knife/comm/wm_connect_api.h"

// Knife::Comm::WirelessManager::disconnect() (0x02091ba0): disconnects a child session (state 0xb) by stopping
// the data sharing and the MP session, then moves to state 0xc.

BOOL Knife_Comm_WirelessManager_disconnect(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 0xb) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing), 0, wmDisconnectDataSharingName)) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndMP(Knife_Comm_WirelessManager_callback_WM_StepTimer5), 0, wmDisconnectMpName)) {
        return FALSE;
    }
    wm->state = 0xc;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}
