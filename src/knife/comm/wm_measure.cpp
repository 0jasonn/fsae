#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/wm_measure_api.h"

// WirelessManager callback at 0x02093584 (invented name, the same shape as callback_WM_PowerOffStep): on success the timer
// counts up, on error it is set to -999.
void Knife_Comm_WirelessManager_callback_WM_StepTimer(void *result) {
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

// WirelessManager::callback_WM_MeasureChannel (0x020935d0): on success keeps the channel with the lowest level so far (in
// lowestBusyLevel and bestChannel) and counts the timer up. An error sets the timer to -999.
void Knife_Comm_WirelessManager_callback_WM_MeasureChannel(void *result) {
    WirelessManagerWork *wm;
    WmMeasureResult *measure;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    measure = (WmMeasureResult *)result;
    if (measure->errCode == 0) {
        if ((s32)measure->level < wm->lowestBusyLevel) {
            wm->lowestBusyLevel = measure->level;
            wm->parentParam.channel = measure->channel;
        }
        wm->stateStep = wm->stateStep + 1;
    } else {
        wm->stateStep = -999;
    }
}

// WirelessManager callback at 0x02093644 (invented name, the same shape as callback_WM_StepTimer).
void Knife_Comm_WirelessManager_callback_WM_StepTimer2(void *result) {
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
