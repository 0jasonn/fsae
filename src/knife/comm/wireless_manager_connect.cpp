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
    *(WMBssDesc *)((u8 *)wm + 0xa00) = *(const WMBssDesc *)((const u8 *)parent + 4);
    wm->connectPhase = 0xff;
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_StartConnectEx((void *)Knife_Comm_WirelessManager_callback_WM_StartConnect, (u16 *)((u8 *)wm + 0xa00), (const u8 *)data, 1, 0), 0, wmStartConnectName)) {
        return FALSE;
    }
    MI_CpuFill8((u8 *)wm + 0x1a0, 0, 0x40);
    wm->gameInfo.magic = 0x464e4b;
    wm->gameInfo.maxChildren = parent->getMaxPlayers() - 1;
    wm->gameInfo.childCount = parent->getCurrentPlayers() - 1;
    MI_CpuCopy8(parent->getUserGameInfo(), (u8 *)wm + 0x28, parent->getUserGameInfoSize());
    WM_FIELD(wm, 0x1a0, const void *) = parent->getUserGameInfo();
    wm->userGameInfoSize = parent->getUserGameInfoSize();
    WM_FIELD(wm, 0x1a8, u32) = *(const u32 *)((const u8 *)parent + 0x48);
    WM_FIELD(wm, 0x1ac, u16) = *(const u16 *)((const u8 *)parent + 0x4c);
    wm->entryEnabled = (*((const u8 *)parent + 0x4f) & 1) ? 1 : 0;
    wm->maxChildren = wm->gameInfo.maxChildren;
    WM_FIELD(wm, 0x1b2, u16) = (*((const u8 *)parent + 0x4f) & 2) ? 1 : 0;
    WM_FIELD(wm, 0x1b4, u16) = 0;
    WM_FIELD(wm, 0x1b6, u16) = 0;
    WM_FIELD(wm, 0x1b8, u16) = 0;
    wm->bestChannel = 0;
    WM_FIELD(wm, 0x1d4, u16) = *(const u16 *)((const u8 *)parent + 0x50);
    WM_FIELD(wm, 0x1d6, u16) = *(const u16 *)((const u8 *)parent + 0x52);
    wm->childDataSize = size + 4;
    wm->state = 10;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}
