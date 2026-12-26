#include "knife/comm/wireless_manager_methods.h"
#include "knife/comm/wm_connect_api.h"

// Knife::Comm::WirelessManager::endParent() (0x02091738): ends the parent session (state 8) by stopping the
// data sharing and the MP session, then moves to state 9.

BOOL Knife_Comm_WirelessManager_endParent(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 8) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing), 0, wmEndParentDataSharingName)) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndMP(Knife_Comm_WirelessManager_callback_WM_StepTimer5), 0, wmEndParentMpName)) {
        return FALSE;
    }
    wm->state = 9;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}
