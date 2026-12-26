#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/wm_connect_api.h"
#include "knife/comm/wireless_names.h"


// WirelessManager callback at 0x02093a1c (invented name): on success the timer counts up, on error it is set to -999.
void Knife_Comm_WirelessManager_callback_WM_StepTimer5(void *result) {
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

// WirelessManager::callback_WM_SetEntry (0x02093a68): clears the flag at 0x1cdc, then on success sets the entry word at
// 0x1ae to the manager flag at 0x1ccc; on error sets the flag from the entry word.
void Knife_Comm_WirelessManager_callback_WM_SetEntry(void *result) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    wm->callPending = 0;
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    if (((WmCallbackHead *)result)->errCode == 0) {
        if (wm->entryFlag != 0) {
            wm->parentParam.entryFlag = 1;
        } else {
            wm->parentParam.entryFlag = 0;
        }
        return;
    }
    wm->entryFlag = (wm->parentParam.entryFlag != 0);
}

// WirelessManager callback at 0x02093adc (invented name): clears the flag at 0x1cdc and runs the result check.
void Knife_Comm_WirelessManager_callback_WM_ClearFlag(void *result) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    wm->callPending = 0;
    (void)Knife_Comm_WirelessManager_checkCallbackResult(wm, result);
}
