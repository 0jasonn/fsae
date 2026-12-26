#include "engine/functions.h"
#include "engine/clz.h"
#include "knife/comm/wireless_manager_methods.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/knife_comm_icon.h"
#include "knife/comm/comm_childinfo_api.h"
#include "knife/comm/wm_measure_api.h"
#include "knife/comm/wm_idle2parent.h"
#include "sdk/wm/wm_system.h"
#include "sdk/mi/mi_memory.h"



// Knife::Comm::WirelessManager::startParent(int, unsigned long, void const*, unsigned long) (0x020914a4): from state 2 (idle)
// with channels allowed, clears the 15 child entries, takes the lowest allowed channel, starts WM_MeasureChannel, fills the
// game info ("KNF", the user info) and the WM_SetParentParameter block (+0x1a0) and enters state 7 (idle to parent).

class StartSection {
public:
    inline StartSection(void) { vtbl = Knife_InterruptDisabledSection_vtable; saved = WM_REG_IME; }
    inline void disable(void) { saved = WM_REG_IME; WM_REG_IME = 0; }
    inline ~StartSection(void) { vtbl = Knife_InterruptDisabledSection_vtable; u16 s = saved; (void)WM_REG_IME; WM_REG_IME = s; }
    void *vtbl;
    u32 saved;
};
BOOL Knife::Comm::WirelessManager::startParent(int maxPlayers, unsigned long childDataSize, const void *userInfo, unsigned long userInfoSize) {
    void *self = this;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;
    u32 tgid;
    s32 i;
    s32 mask;

    StartSection section;
    tgid = WM_GetNextTgid();
    section.disable();
    childDataSize += 4;
    if (wm->state != 2) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->channelMask == 0) {
        return FALSE;
    }
    for (i = 0; i < 15; i++) {
        Knife_Comm_ChildInfo_cleanup((u8 *)wm + 0x1a04 + i * 0x28);
    }
    mask = wm->channelMask;
    mask = 32 - CountLeadingZeros(~mask & (mask - 1));
    wm->channel = mask + 1;
    wm->lowestBusyLevel = 100;
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_MeasureChannel((void *)Knife_Comm_WirelessManager_callback_WM_MeasureChannel, 0, 0, (u16)wm->channel, 0x14), 0, wmStartParentMeasureName)) {
        return FALSE;
    }
    wm->gameInfo.magic = 0x464e4b;
    wm->gameInfo.maxChildren = maxPlayers - 1;
    wm->gameInfo.childCount = 0;
    if (userInfo != NULL) {
        MI_CpuCopy8(userInfo, (u8 *)wm + 0x28, userInfoSize);
    }
    MI_CpuFill8((u8 *)wm + 0x1a0, 0, 0x40);
    WM_FIELD(wm, 0x1a0, void *) = &wm->gameInfo;
    wm->userGameInfoSize = userInfoSize + 8;
    WM_FIELD(wm, 0x1a8, u32) = 0x800602;
    WM_FIELD(wm, 0x1ac, u16) = tgid;
    wm->entryEnabled = 1;
    wm->maxChildren = maxPlayers - 1;
    WM_FIELD(wm, 0x1b2, u16) = 0;
    WM_FIELD(wm, 0x1b4, u16) = 0;
    WM_FIELD(wm, 0x1b6, u16) = 0;
    WM_FIELD(wm, 0x1b8, u16) = WM_GetDispersionBeaconPeriod();
    wm->bestChannel = 0;
    WM_FIELD(wm, 0x1d4, u16) = childDataSize * maxPlayers + 4;
    WM_FIELD(wm, 0x1d6, u16) = childDataSize;
    wm->tgid = tgid;
    wm->entryFlag = 1;
    wm->childDataSize = childDataSize;
    wm->state = 7;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}
