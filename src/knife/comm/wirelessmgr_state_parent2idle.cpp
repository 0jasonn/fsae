#include "knife/comm/wm_work.h"
#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_callbacks_api.h"
#include "knife/comm/wm_child_api.h"
#include "knife/comm/wireless_names.h"

// Knife::Comm::WirelessManager state update functions (plain names, self is the manager). The state machine is kept in
// WirelessManagerWork: state (0x1cc4), timer (0x1cd8, the step inside a state) and the controller flag (0x1cdc).


extern "C" void Knife_Comm_WirelessManager_callback_WM_PowerOffStep(void *result);
extern "C" void Knife_Comm_ChildInfo_cleanup(void *child);

// update_parent2idle: step 1 ends the parent (WM_EndParent) and step 3 clears the child entries, like update_reset.
extern "C" void Knife_Comm_WirelessManager_update_parent2idle(void *self);
void Knife_Comm_WirelessManager_update_parent2idle(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    u32 code;
    s32 i;
    u8 *child;

    switch (w->stateStep) {
    case 0:
    case 2:
        break;
    case 1:
        Knife_Comm_WirelessManager_deleteMPBuffer(self);
        code = WM_EndParent((void *)Knife_Comm_WirelessManager_callback_WM_StepTimer3);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmEndParentName) != 0) {
            w->stateStep = 2;
        } else {
            Knife_Comm_WirelessManager_internalReset(self);
        }
        break;
    case 3:
        child = (u8 *)self + 0x204;
        child = child + 0x1800;
        for (i = 0; i < 15; i++) {
            Knife_Comm_ChildInfo_cleanup(child + i * 0x28);
        }
        w->state = 2;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    }
}
