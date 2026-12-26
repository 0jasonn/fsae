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

// update_scan2idle: the scan step (timer 1) returns to idle with state 2 and clears the flag.
extern "C" void Knife_Comm_WirelessManager_update_scan2idle(void *self);
void Knife_Comm_WirelessManager_update_scan2idle(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;

    if (w->stateStep != 0) {
        if (w->stateStep == 1) {
            w->state = 2;
            w->stateStep = 0;
            w->callPending = 0;
        }
    }
}
