#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/wm_connect_api.h"
#include "knife/comm/wireless_names.h"



// WirelessManager callback at 0x020938e4 (invented name): on success the timer counts up, on error it is set to -999.
void Knife_Comm_WirelessManager_callback_WM_StepTimer4(void *result) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    if (((WmCallbackHead *)result)->errCode == 0) {
        wm->stateStep = wm->stateStep + 1;
    } else {
        wm->stateStep = -999;
    }
}

