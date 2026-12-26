#include "engine/functions.h"
#include "knife/comm/wm_child_api.h"
#include "knife/comm/wm_measure_api.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/wm_mp_api.h"
#include "knife/comm/wirelessmanager.h"
#include "sdk/wm/wm_start_parent.h"
#include "knife/comm/wm_idle2parent.h"

// Knife::Comm::WirelessManager::update_idle2parent() (0x02092c0c): the idle-to-parent step, run by the timer at +0x1cd8.
// Step 1 measures the next channel, or sets the parent parameter once the channels are done; step 3 starts the parent
// (child entry callback); step 5 allocates the MP buffers and starts MP; step 7 enters the parent state (8). A failed WM call
// resets the manager.

void Knife_Comm_WirelessManager_update_idle2parent(void *self) {
    WirelessManagerWork *wm = (WirelessManagerWork *)self;
    s32 ret;

    switch (wm->stateStep) {
    case 1:
        Knife_Comm_WirelessManager_stepNextChannel(self);
        if (wm->channel > 0) {
            ret = Knife_Comm_WirelessManager_handleResult(
                self, WM_MeasureChannel((void *)Knife_Comm_WirelessManager_callback_WM_MeasureChannel, 0, 0, (u16)wm->channel, 0x14), 0,
                wmMeasureChannelName);
            if (ret != 0) {
                wm->stateStep = 0;
                return;
            }
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        } else {
            ret = Knife_Comm_WirelessManager_handleResult(
                self, WM_SetParentParameter((void *)Knife_Comm_WirelessManager_callback_WM_StepTimer2, (u8 *)self + 0x1a0), 0,
                wmSetParentParameterName);
            if (ret != 0) {
                wm->stateStep = 2;
                return;
            }
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        }
    case 3:
        ret = Knife_Comm_WirelessManager_handleResult(
            self, WM_StartParent((void *)Knife_Comm_WirelessManager_callback_WM_ChildEntry), 0, wmStartParentName);
        if (ret != 0) {
            wm->stateStep = 4;
            return;
        }
        Knife_Comm_WirelessManager_internalReset(self);
        return;
    case 5:
        if (Knife_Comm_WirelessManager_allocMPBuffer(self) != 0) {
            ret = Knife_Comm_WirelessManager_handleResult(
                self, WM_StartMP((void *)Knife_Comm_WirelessManager_callback_WM_StartMP, wm->recvBuf, (u16)wm->recvSize, wm->sendBuf, (u16)wm->sendSize, 1),
                0, wmParentStartMpName);
            if (ret != 0) {
                wm->stateStep = 6;
                return;
            }
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        }
        Knife_Comm_WirelessManager_internalReset(self);
        return;
    case 7:
        wm->state = 8;
        wm->stateStep = 0;
        wm->callPending = 0;
        return;
    }
}
