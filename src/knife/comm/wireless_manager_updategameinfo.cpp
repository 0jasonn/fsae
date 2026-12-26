#include "engine/functions.h"
#include "knife/comm/wm_connect_api.h"
#include "knife/comm/wireless_manager_methods.h"

// Knife::Comm::WirelessManager::updateUserGameInfo() (0x02091eb4): fills the "KNF" game-info block with the
// current user value and link level and pushes it through WM_SetGameInfo.
// The file also emits the WmInterruptSection destructor (0x02090e80) as an out-of-line copy of the inline class
// destructor declared in knife/comm/wireless_manager_c.h (it matches the ROM's _ZN18WmInterruptSectionD1Ev).

BOOL Knife_Comm_WirelessManager_updateUserGameInfo(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;
    s32 linkLevel;
    u16 isFlag;
    u32 paramD;
    u16 paramA;
    s32 flag;

    if (wm->state != 8) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    wm->gameInfo.magic = 0x464e4b;
    wm->gameInfo.maxChildren = wm->parentParam.maxEntry;
    linkLevel = Knife_Comm_WirelessManager_getLinkLevel(self);
    wm->gameInfo.childCount = linkLevel - 1;
    isFlag = wm->parentParam.entryFlag;
    paramD = wm->tgid;
    flag = isFlag != 0;
    paramA = wm->parentParam.userGameInfoLength;
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_SetGameInfo(Knife_Comm_WirelessManager_callback_WM_ClearFlag, &wm->gameInfo, paramA, 0x800602, paramD, flag), 0, wmSetGameInfoName)) {
        return FALSE;
    }
    wm->callPending = 1;
    return TRUE;
}
