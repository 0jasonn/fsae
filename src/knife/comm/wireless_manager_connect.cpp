#include "engine/functions.h"
#include "knife/comm/wireless_manager_methods.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/wm_bssdesc.h"
#include "knife/comm/comm_parentinfo.h"
#include "knife/comm/wm_connect_callbacks.h"
#include "sdk/wm/wm_standard.h"
#include "sdk/mi/mi_memory.h"

extern char wmStartConnectName[]; // the name passed to handleResult after WM_StartConnectEx (connect)

// Knife::Comm::WirelessManager::connect(ParentInfo const*, unsigned long, void const*) (0x02091870): from state 2 (idle)
// with channels allowed, copies the parent's beacon description (WMBssDesc at +0xa00 of the manager), starts
// WM_StartConnectEx, fills the game info from the parent's and enters state 10 (idle to child).
BOOL Knife::Comm::WirelessManager::connect(const ParentInfo *parent, unsigned long size, const void *data) {
    void *self = this;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;
    WmInterruptSection section;

    if (wm->state != 2) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->channelMask == 0) {
        return FALSE;
    }
    wm->bssDesc = parent->bssDesc;
    wm->connectPhase = 0xff;
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_StartConnectEx((void *)Knife_Comm_WirelessManager_callback_WM_StartConnect, (u16 *)(&wm->bssDesc), (const u8 *)data, 1, 0), 0, wmStartConnectName)) {
        return FALSE;
    }
    MI_CpuFill8(&wm->parentParam, 0, 0x40);
    wm->gameInfo.magic = 0x464e4b;
    wm->gameInfo.maxChildren = parent->getMaxPlayers() - 1;
    wm->gameInfo.childCount = parent->getCurrentPlayers() - 1;
    MI_CpuCopy8(parent->getUserGameInfo(), wm->userInfo, parent->getUserGameInfoSize());
    wm->parentParam.userGameInfo = (u8 *)parent->getUserGameInfo();
    wm->parentParam.userGameInfoLength = parent->getUserGameInfoSize();
    wm->parentParam.ggid = parent->bssDesc.gameInfo.ggid;
    wm->parentParam.tgid = parent->bssDesc.gameInfo.tgid;
    wm->parentParam.entryFlag = (parent->bssDesc.gameInfo.attribute & 1) ? 1 : 0;
    wm->parentParam.maxEntry = wm->gameInfo.maxChildren;
    wm->parentParam.multiBootFlag = (parent->bssDesc.gameInfo.attribute & 2) ? 1 : 0;
    wm->parentParam.ksFlag = 0;
    wm->parentParam.csFlag = 0;
    wm->parentParam.beaconPeriod = 0;
    wm->parentParam.channel = 0;
    wm->parentParam.parentMaxSize = parent->bssDesc.gameInfo.parentMaxSize;
    wm->parentParam.childMaxSize = parent->bssDesc.gameInfo.childMaxSize;
    wm->childDataSize = size + 4;
    wm->state = 10;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}
