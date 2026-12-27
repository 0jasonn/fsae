// Knife::Comm::WirelessManager (0x020909c8 to 0x02093b5c): the singleton, power, scan, parent and child sessions,
// the state machine that update() runs and the callbacks of the WM library calls. The compiler also put the
// constructors and destructors of the manager's ParentInfo and ChildInfo entries in this unit.

#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_parentinfo.h"
#include "knife/comm/wireless_manager.h"
#include "sdk/wm/wm_system.h"
#include "engine/chain.h"
#include "knife/comm/wirelessmgr.h"
#include "knife/comm/wirelessmanager.h"
#include "knife/comm/interrupt_section.h"
#include "knife/comm/wireless_manager_methods.h"
#include "sdk/wm/wm_enable.h"
#include "knife/comm/wireless_scan.h"
#include "engine/clz.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/knife_comm_icon.h"
#include "knife/comm/comm_childinfo_api.h"
#include "knife/comm/wm_measure_api.h"
#include "knife/comm/wm_idle2parent.h"
#include "sdk/mi/mi_memory.h"
#include "knife/comm/wm_connect_api.h"
#include "knife/comm/wm_bssdesc.h"
#include "knife/comm/wm_connect_callbacks.h"
#include "sdk/wm/wm_standard.h"
#include "sdk/card/card.h"
#include "knife/comm/wirelessmanager_connected_api.h"
#include "knife/comm/wm_irq.h"
#include "knife/comm/stub_noop_a_api.h"
#include "knife/comm/stub_noop_b_api.h"
#include "knife/comm/wm_mp_api.h"
#include "knife/comm/wm_callbacks_api.h"
#include "knife/comm/wireless_names.h"
#include "knife/comm/wm_child_api.h"
#include "sdk/wm/wm_start_parent.h"
#include "knife/comm/comm_interrupt_api.h"
#include "knife/comm/comm_dtors_api.h"

// WirelessManager singleton (0x020909c8) and its initializer with the allocator (0x02090a1c, 0x26c bytes). The object
// lives in bss at wirelessManagerInstance, its guard word is at data_021770bc + 4 (bit 0 set once constructed), and its
// destructor (0x020923b4) is registered with __register_global_object.

extern u32 data_021770bc[]; // guard word at +4 (bss)
extern u8 wirelessManagerDtorNode[];  // the handle passed to the exit registration (bss)
extern u8 wirelessManagerInstance[];  // the WirelessManager object (bss)

// The allocator the manager is initialized with (WirelessAllocator): slot 0 allocates, slot 1 frees. Pure virtual so
// no vtable is emitted.
class WirelessAllocatorIface {
public:
    virtual void *allocate(u32 size, u32 align) = 0;
    virtual void deallocate(void *block) = 0;
};

// Knife_Comm_WirelessManager_getInstance (0x020909c8, C++ linkage as declared in functions.h): returns the singleton, constructing it on the first
// call. The name is the dsd name for now; the original is a static local of WirelessManager::getInstance.
void *Knife_Comm_WirelessManager_getInstance(void) {
    if ((data_021770bc[1] & 1) == 0) {
        Knife_Comm_WirelessManager_WirelessManager(wirelessManagerInstance);
        __register_global_object(wirelessManagerInstance, (void *)Knife_Comm_WirelessManager_dtor_WirelessManager_0923b4, wirelessManagerDtorNode);
        data_021770bc[1] = data_021770bc[1] | 1;
    }
    return wirelessManagerInstance;
}

// WirelessManager::init(WirelessAllocator*, unsigned long) (0x02090a1c, no original name): stores the allocator, allocates
// the two buffers (0xf00 and 0x400 bytes, aligned to 0x20), starts the WM library with dmaNo and clears the manager
// state. FALSE on any failure, with the buffers freed.
BOOL Knife_Comm_WirelessManager_init(void *self, void *allocatorPtr, u32 dmaNo) {
    WirelessManagerWork *wm;
    WirelessAllocatorIface *allocator;
    s32 i;

    wm = (WirelessManagerWork *)self;
    allocator = (WirelessAllocatorIface *)allocatorPtr;
    if (allocator == NULL) {
        return 0;
    }
    if (wm->allocator != NULL) {
        return 0;
    }
    wm->wmWorkBuffer = allocator->allocate(0xf00, 0x20);
    if (wm->wmWorkBuffer == NULL) {
        return 0;
    }
    wm->scanBuffer = allocator->allocate(0x400, 0x20);
    if (wm->wmWorkBuffer == NULL) {
        allocator->deallocate(wm->wmWorkBuffer);
        wm->wmWorkBuffer = NULL;
        return 0;
    }
    if (WM_Init(wm->wmWorkBuffer, dmaNo) != 0) {
        allocator->deallocate(wm->wmWorkBuffer);
        allocator->deallocate(wm->scanBuffer);
        wm->wmWorkBuffer = NULL;
        wm->scanBuffer = NULL;
        return 0;
    }
    wm->allocator = allocator;
    MI_CpuFill8(&wm->gameInfo, 0, 0x70);
    MI_CpuFill8(&wm->userInfo[0x68], 0, 0x10);
    MI_CpuFill8(&wm->parentParam, 0, 0x40);
    MI_CpuFill8(&wm->dataSharing, 0, 0x820);
    MI_CpuFill8(&wm->bssDesc, 0, 0xc0);
    MI_CpuFill8(&wm->recvData, 0, 0x200);
    MI_CpuFill8(&wm->sendAids, 0, 0x100);
    MI_CpuFill8(wm->scanBuffer, 0, 0x400);
    MI_CpuFill8(&wm->scanParam, 0, 0x44);
    MI_CpuFill8(wm->sharedData, 0, 0x40);
    wm->scanMode = 1;
    wm->entryFlag = 1;
    wm->recvBuf = NULL;
    wm->sendBuf = NULL;
    wm->recvSize = 0;
    wm->sendSize = 0;
    wm->endScanRequest = 0;
    wm->channel = 0;
    wm->state = 0;
    wm->maxLevel = 0;
    wm->childDataSize = 0;
    wm->stateStep = 0;
    wm->callPending = 0;
    wm->noDataFlag = 0;
    wm->connectPhase = 0;
    wm->unk_1ce8 = 0;
    wm->lowestBusyLevel = 100;
    wm->channelMask = 0;
    wm->tgid = 0;
    wm->connectedAids = 0;
    wm->receivedAidMask = 0;
    for (i = 0; i < 16; i++) {
        wm->parents[i].cleanup();
    }
    for (i = 0; i < 15; i++) {
        Knife_Comm_ChildInfo_cleanup(&wm->children[i]);
    }
    return 1;
}

// Knife::Comm::WirelessManager::update() (0x02090c88): runs with interrupts disabled. Dispatches on the state index
// (0 to 15) to the state functions, then decrements the TTL of the 16 parent entries while connected.

void Knife_Comm_WirelessManager_update(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm;
    s32 i;

    wm = (WirelessManagerWork *)self;
    if (wm->allocator == NULL) {
        return;
    }
    if (wm->stateStep == -999) {
        Knife_Comm_WirelessManager_internalReset(self);
    }
    if (wm->stateStep == -1000) {
        wm->state = 15;
        wm->stateStep = 0;
    }
    wm->noDataFlag = 0;
    switch (wm->state) {
    case 0: Knife_Comm_WirelessManager_update_empty0(self); break;
    case 1: Knife_Comm_WirelessManager_update_off2idle(self); break;
    case 2: Knife_Comm_WirelessManager_update_idle(self); break;
    case 3: Knife_Comm_WirelessManager_update_idle2off(self); break;
    case 4: Knife_Comm_WirelessManager_update_waitScan(self); break;
    case 5: Knife_Comm_WirelessManager_update_scan(self); break;
    case 6: Knife_Comm_WirelessManager_update_scan2idle(self); break;
    case 7: Knife_Comm_WirelessManager_update_idle2parent(self); break;
    case 8: Knife_Comm_WirelessManager_update_parent(self); break;
    case 9: Knife_Comm_WirelessManager_update_parent2idle(self); break;
    case 10: Knife_Comm_WirelessManager_update_idle2child(self); break;
    case 11: Knife_Comm_WirelessManager_update_child(self); break;
    case 12: Knife_Comm_WirelessManager_update_child2idle(self); break;
    case 13: Knife_Comm_WirelessManager_update_reset(self); break;
    case 14: Knife_Comm_WirelessManager_update_empty14(self); break;
    case 15: Knife_Comm_WirelessManager_update_empty15(self); break;
    }
    if (wm->state >= 2) {
        for (i = 0; i < 16; i++) {
            wm->parents[i].decrementTTL();
        }
    }
}

namespace Knife {
namespace Comm {

s32 WirelessManager::getState() const {
    InterruptDisabledSection section;
    return state;
}

}
}

// Knife_Comm_WirelessManager_isCallPending (0x02090ecc, C++ linkage as declared in functions.h): the flag at 0x1cdc.

s32 Knife_Comm_WirelessManager_isCallPending(void *manager) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)manager;
    return wm->callPending;
}

// Knife::Comm::WirelessManager::turnOn / turnOff / reset (0x02090ed8..0x020912a4). Each runs with
// interrupts disabled (WmInterruptSection), rejects an unexpected state, performs the SDK call through
// handleResult, and moves to the next state.

// Knife::Comm::WirelessManager::turnOn(bool) (0x02090ed8)
BOOL Knife_Comm_WirelessManager_turnOn(void *self, BOOL on) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 0) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (OS_IsAvailableWireless() == 0) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_Enable(Knife_Comm_WirelessManager_callback_WM_EnableStep), 0, wmEnableName)) {
        return FALSE;
    }
    wm->state = 1;
    wm->stateStep = 0;
    wm->callPending = 1;
    wm->connectPhase = 0;
    return TRUE;
}

// Knife::Comm::WirelessManager::turnOff() (0x02090ff4)
BOOL Knife_Comm_WirelessManager_turnOff(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state < 2) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->state == 2) {
        if (!Knife_Comm_WirelessManager_handleResult(self, WM_PowerOff(Knife_Comm_WirelessManager_callback_WM_PowerOffStep), 0, wmPowerOffName)) {
            return FALSE;
        }
        wm->stateStep = 2;
    } else {
        if (wm->state == 8 || wm->state == 0xb) {
            WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing);
        }
        if (!Knife_Comm_WirelessManager_handleResult(self, WM_Reset(Knife_Comm_WirelessManager_callback_WM_Reset), 0, wmPowerResetName)) {
            return FALSE;
        }
        wm->stateStep = 0;
    }
    wm->callPending = 1;
    wm->state = 3;
    wm->connectPhase = 0;
    return TRUE;
}

// Knife::Comm::WirelessManager::reset() (0x02091184)
BOOL Knife_Comm_WirelessManager_reset(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state < 2) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->state == 8 || wm->state == 0xb) {
        WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing);
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_Reset(Knife_Comm_WirelessManager_callback_WM_Reset), 0, wmDisableResetName)) {
        return FALSE;
    }
    wm->state = 0xd;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}

// Knife::Comm::WirelessManager::startScan(bool, unsigned char const*) (0x020912a4): from state 2 (idle) or 5 (scanning), with
// channels allowed, clears the scan parameter block (+0xcc0) and fills it (result buffer, 0x400 bytes, allowed channels,
// dispersion scan period, the given BSSID or broadcast, scan type 1), then starts WM_StartScanEx. On success the state
// becomes 4 (waiting for the scan to start) and the timer is cleared. Runs with interrupts disabled.
BOOL Knife_Comm_WirelessManager_startScan(void *self, BOOL scanMode, const u8 *bssid) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 2 && wm->state != 5) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (wm->channelMask == 0) {
        return FALSE;
    }
    MI_CpuFill8(&wm->scanParam, 0, 0x44);
    wm->scanParam.scanBuf = wm->scanBuffer;
    wm->scanParam.scanBufSize = 0x400;
    wm->scanParam.channelList = wm->channelMask;
    wm->scanParam.maxChannelTime = WM_GetDispersionScanPeriod();
    if (bssid != NULL) {
        MI_CpuCopy8(bssid, wm->scanParam.bssid, 6);
    } else {
        MI_CpuFill8(wm->scanParam.bssid, 0xff, 6);
    }
    wm->scanParam.scanType = 1;
    wm->scanParam.ssidLength = 0;
    wm->scanMode = scanMode;
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_StartScanEx((void *)Knife_Comm_WirelessManager_callback_WM_StartScanEx, &wm->scanParam), 0, wmStartScanExName)) {
        return FALSE;
    }
    wm->state = 4;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}

// WirelessManager::requestEndScan (0x02091464, no original name): a leaf function (no interrupt object; REG_IME is
// saved and restored directly). While scanning (state 5) sets the end-of-scan flag at 0xcb9 and returns TRUE.
extern "C" BOOL Knife_Comm_WirelessManager_requestEndScan(void *self);
BOOL Knife_Comm_WirelessManager_requestEndScan(void *self) {
    u16 savedIme;
    WirelessManagerWork *wm;

    savedIme = WM_REG_IME;
    WM_REG_IME = 0;
    wm = (WirelessManagerWork *)self;
    if (wm->state != 5) {
        (void)WM_REG_IME;
        WM_REG_IME = savedIme;
        return FALSE;
    }
    ((WirelessManagerWork *)self)->endScanRequest = 1;
    (void)WM_REG_IME;
    WM_REG_IME = savedIme;
    return TRUE;
}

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
        Knife_Comm_ChildInfo_cleanup(&wm->children[i]);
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
        MI_CpuCopy8(userInfo, wm->userInfo, userInfoSize);
    }
    MI_CpuFill8(&wm->parentParam, 0, 0x40);
    wm->parentParam.userGameInfo = (u8 *)&wm->gameInfo;
    wm->parentParam.userGameInfoLength = userInfoSize + 8;
    wm->parentParam.ggid = 0x800602;
    wm->parentParam.tgid = tgid;
    wm->parentParam.entryFlag = 1;
    wm->parentParam.maxEntry = maxPlayers - 1;
    wm->parentParam.multiBootFlag = 0;
    wm->parentParam.ksFlag = 0;
    wm->parentParam.csFlag = 0;
    wm->parentParam.beaconPeriod = WM_GetDispersionBeaconPeriod();
    wm->parentParam.channel = 0;
    wm->parentParam.parentMaxSize = childDataSize * maxPlayers + 4;
    wm->parentParam.childMaxSize = childDataSize;
    wm->tgid = tgid;
    wm->entryFlag = 1;
    wm->childDataSize = childDataSize;
    wm->state = 7;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}

// Knife::Comm::WirelessManager::endParent() (0x02091738): ends the parent session (state 8) by stopping the
// data sharing and the MP session, then moves to state 9.

BOOL Knife_Comm_WirelessManager_endParent(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 8) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing), 0, wmEndParentDataSharingName)) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndMP(Knife_Comm_WirelessManager_callback_WM_StepTimer5), 0, wmEndParentMpName)) {
        return FALSE;
    }
    wm->state = 9;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}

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

// Knife::Comm::WirelessManager::disconnect() (0x02091ba0): disconnects a child session (state 0xb) by stopping
// the data sharing and the MP session, then moves to state 0xc.

BOOL Knife_Comm_WirelessManager_disconnect(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 0xb) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing), 0, wmDisconnectDataSharingName)) {
        return FALSE;
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_EndMP(Knife_Comm_WirelessManager_callback_WM_StepTimer5), 0, wmDisconnectMpName)) {
        return FALSE;
    }
    wm->state = 0xc;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}

// Knife::Comm::WirelessManager::getConnectResult() const (0x02091cd8): the connect result for the current state, read with
// interrupts off: 0xff while connecting (state 10), 1 once connected (state 11), the connect phase in state 2, else 0.
// The state is read before the interrupt mask is cleared.

extern "C" {
s32 Knife_Comm_WirelessManager_getConnectResult(void *self);
}

s32 Knife_Comm_WirelessManager_getConnectResult(void *self) {
    WirelessManagerWork *wm = (WirelessManagerWork *)self;
    u16 savedIme = WM_REG_IME;
    s32 state = wm->state;

    WM_REG_IME = 0;
    if (state == 10) {
        (void)WM_REG_IME;
        WM_REG_IME = savedIme;
        return 0xff;
    }
    if (state == 11) {
        (void)WM_REG_IME;
        WM_REG_IME = savedIme;
        return 1;
    }
    if (state == 2) {
        (void)WM_REG_IME;
        WM_REG_IME = savedIme;
        return wm->connectPhase;
    }
    (void)WM_REG_IME;
    WM_REG_IME = savedIme;
    return 0;
}

// WirelessManager::getMaxParents() (0x02091d38, no original name): the number of parent entries (16).
s32 Knife_Comm_WirelessManager_getMaxParents(void *self) {
    return 0x10;
}

namespace Knife {
namespace Comm {

const ParentInfo *WirelessManager::getScanResult(int index) const {
    InterruptDisabledSection section;
    const ParentInfo *parent = &parents[index];
    if (parent->emptyFlag != 0) {
        return 0;
    }
    return parent;
}

}
}

extern "C" {
u32 WM_SetEntry(void *callback, BOOL flag);
void Knife_Comm_WirelessManager_callback_WM_SetEntry(void *result);
BOOL Knife_Comm_WirelessManager_setEntry(void *self, BOOL flag);
}

// Knife::Comm::WirelessManager::setEntry(bool) (0x02091d84): only as a parent (state 8) while no call is pending. Stores the
// flag (+0x1ccc), starts WM_SetEntry and on success sets the pending-call flag (+0x1cdc). Runs with interrupts disabled.
BOOL Knife_Comm_WirelessManager_setEntry(void *self, BOOL flag) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    if (wm->state != 8) {
        return FALSE;
    }
    if (Knife_Comm_WirelessManager_isCallPending(self) != 0) {
        return FALSE;
    }
    wm->entryFlag = flag;
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_SetEntry((void *)Knife_Comm_WirelessManager_callback_WM_SetEntry, flag), 0, wmSetEntryName)) {
        return FALSE;
    }
    wm->callPending = 1;
    return TRUE;
}

// Knife::Comm::WirelessManager state helpers. Each one saves REG_IME, clears it, reads the state at 0x1cc4 and restores
// REG_IME before returning. The state values used here: 8 (parent) and 11 (child).

// WirelessManager::getParentFlag (0x02091e7c, invented name): the byte at 0x1ccc while the state is 8, otherwise 0.
extern "C" u8 Knife_Comm_WirelessManager_getParentFlag(void *self);
u8 Knife_Comm_WirelessManager_getParentFlag(void *self) {
    u16 savedIme;
    s32 state;
    u8 flag;

    savedIme = WM_REG_IME;
    state = ((WirelessManagerWork *)self)->state;
    WM_REG_IME = 0;
    if (state != 8) {
        (void)WM_REG_IME;
        WM_REG_IME = savedIme;
        return 0;
    }
    (void)WM_REG_IME;
    flag = ((WirelessManagerWork *)self)->entryFlag;
    WM_REG_IME = savedIme;
    return flag;
}

// Knife::Comm::WirelessManager::updateUserGameInfo() (0x02091eb4): fills the "KNF" game-info block with the
// current user value and link level and pushes it through WM_SetGameInfo.
// This unit also emits the WmInterruptSection destructor (0x02090e80) as an out-of-line copy of the inline class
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

namespace Knife {
namespace Comm {

u32 WirelessManager::getSharedDataSize() const {
    InterruptDisabledSection section;
    const s32 state = this->state;

    if (state != 8 && state != 11) {
        return 0;
    }

    return static_cast<u32>(childDataSize) - 4;
}

}
}

// Updates the recipient mask and packet data while interrupts are disabled.
void Knife_Comm_WirelessManager_setSendPacket(void *self, const void *packet) {
    WmInterruptSection section;
    WirelessManagerWork *manager;
    u16 aids;

    manager = (WirelessManagerWork *)self;
    if (manager->state != 8 && manager->state != 11) {
        return;
    }
    aids = (u16)(WM_GetConnectedAIDs() | 1);
    manager->sendAids = aids;
    manager->sendReceived = 0;
    MI_CpuCopy8(packet, manager->sendData, (u32)(manager->childDataSize - 4));
}

namespace Knife {
namespace Comm {

const void *WirelessManager::getSharedData(int index) const {
    InterruptDisabledSection section;
    const s32 state = this->state;

    if (state != 8 && state != 11) {
        return 0;
    }

    u32 slot = sharedData[index];
    if (slot == 0) {
        return 0;
    }

    return reinterpret_cast<const void *>(slot + 4);
}

u32 WirelessManager::getReceivedAIDs() const {
    InterruptDisabledSection section;
    const s32 state = this->state;

    if (state != 8 && state != 11) {
        return 0;
    }

    return receivedAidMask;
}

}
}

// WirelessManager::getFrameFlag (0x020921b0, no original name): the byte at 0x1cdd that update clears each frame.
extern "C" u8 Knife_Comm_WirelessManager_getFrameFlag(void *self);
u8 Knife_Comm_WirelessManager_getFrameFlag(void *self) {
    return ((WirelessManagerWork *)self)->noDataFlag;
}

int Knife_Comm_WirelessManager_getAID(void *self) {
    WirelessManagerWork *manager;
    s32 state;

    manager = (WirelessManagerWork *)self;
    state = manager->state;
    WmInterruptSection section;
    if (state != 8 && state != 11) {
        return -1;
    }
    return WM_GetAID();
}

// WirelessManager::getConnectedAIDs() const (0x02092234): the connected players as a bit mask (the parent's own bit set)
// while it is the parent (state 8), the stored mask as a child (state 11), else 0
u16 Knife_Comm_WirelessManager_getConnectedAIDs(const void *self) {
    const WirelessManagerWork *manager = (const WirelessManagerWork *)self;
    WmInterruptSection section;
    s32 state = manager->state;

    if (state == 8) {
        return WM_GetConnectedAIDs() | 1;
    }
    if (state == 11) {
        return manager->connectedAids;
    }
    return 0;
}

extern "C" s32 MATH_CountPopulation(u32 value);

// WirelessManager::getLinkLevel() const (0x020922d0): the number of set bits in the connected AIDs.
s32 Knife_Comm_WirelessManager_getLinkLevel(void *self) {
    return MATH_CountPopulation(Knife_Comm_WirelessManager_getConnectedAIDs(self));
}

// WM_GetLinkLevel wrapper (0x020922e0, invented name): a tail call to the SDK function.
s32 Knife_Comm_WirelessManager_sdkGetLinkLevel(void *self) {
    return WM_GetLinkLevel();
}

// Empty WirelessManager function (0x020922ec, invented name).
void Knife_Comm_WirelessManager_noop_020922ec(void) {
}

// Knife::Comm::ParentInfo::ParentInfo (0x020922f0): sets the vtable and cleans up. Plain function taking self.

void *Knife_Comm_ParentInfo_ParentInfo(void *self) {
    Knife::Comm::ParentInfo *info;

    info = (Knife::Comm::ParentInfo *)self;
    info->vtbl = (void *)Knife_Comm_ParentInfo_vtable;
    info->cleanup();
    return self;
}

// Knife::Comm::ChildInfo::ChildInfo (0x02092310): sets the vtable and cleans up. Plain function taking self.

extern char Knife_Comm_ChildInfo_vtable[]; // ChildInfo vtable (rodata)

void *Knife_Comm_ChildInfo_ChildInfo(void *self) {
    *(void **)self = Knife_Comm_ChildInfo_vtable;
    Knife_Comm_ChildInfo_cleanup(self);
    return self;
}

// Empty WirelessManager function (0x02092330, invented name).
void Knife_Comm_WirelessManager_noop_02092330(void) {
}

// Knife::Comm::WirelessManager constructor (0x02092334) and destructors (0x020923b4 and the deleting one at 0x020923fc).
// The manager holds 16 ParentInfo entries (0xd0 bytes, from +0xd04) and 15 ChildInfo entries (0x28 bytes, from +0x1a04).
// The constructor stores the vtable pointer at +0 and clears the allocator at +0x1c9c.

void *Knife_Comm_WirelessManager_WirelessManager(void *self) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)self;
    *(void **)self = Knife_Comm_WirelessManager_vtable;
    __cxa_vec_ctor(((WirelessManagerWork *)self)->parents, 16, 0xd0, (void *)Knife_Comm_ParentInfo_ParentInfo, (void *)Knife_Comm_WirelessManager_noop_020922ec);
    __cxa_vec_ctor(((WirelessManagerWork *)self)->children, 15, 0x28, (void *)Knife_Comm_ChildInfo_ChildInfo, (void *)Knife_Comm_WirelessManager_noop_02092330);
    wm->allocator = NULL;
    return self;
}

// ~WirelessManager (0x020923b4): destroys the ChildInfo array and then the ParentInfo array. The dtors are empty.
void *Knife_Comm_WirelessManager_dtor_WirelessManager_0923b4(void *self) {
    __cxa_vec_cleanup(((WirelessManagerWork *)self)->children, 15, 0x28, (void *)Knife_Comm_WirelessManager_noop_02092330);
    __cxa_vec_cleanup(((WirelessManagerWork *)self)->parents, 16, 0xd0, (void *)Knife_Comm_WirelessManager_noop_020922ec);
    return self;
}

// Deleting destructor (0x020923fc): the same arrays, then the block is freed.
void *Knife_Comm_WirelessManager_dtor_WirelessManager_0923fc(void *self) {
    __cxa_vec_cleanup(((WirelessManagerWork *)self)->children, 15, 0x28, (void *)Knife_Comm_WirelessManager_noop_02092330);
    __cxa_vec_cleanup(((WirelessManagerWork *)self)->parents, 16, 0xd0, (void *)Knife_Comm_WirelessManager_noop_020922ec);
    operator delete(self);
    return self;
}

// WirelessManager::allocMPBuffer (0x0209244c, invented name): frees the buffers, then allocates the send buffer (size from
// WM_GetMPSendBufferSize, at most 0x200) and the receive buffer (at most 0x400), both aligned to 0x20. FALSE on any failure
// (buffers freed again, OS_Terminate on an allocation failure).
BOOL Knife_Comm_WirelessManager_allocMPBuffer(void *self) {
    WirelessManagerWork *wm;
    WmAllocatorIface *allocator;
    u32 size;

    wm = (WirelessManagerWork *)self;
    Knife_Comm_WirelessManager_deleteMPBuffer(self);
    size = WM_GetMPSendBufferSize();
    wm->sendSize = size;
    if (size == 0 || size > 0x200) {
        Knife_Comm_WirelessManager_deleteMPBuffer(self);
        return 0;
    }
    allocator = (WmAllocatorIface *)wm->allocator;
    wm->sendBuf = allocator->allocate(size, 0x20);
    if (wm->sendBuf == NULL) {
        OS_Terminate();
        Knife_Comm_WirelessManager_deleteMPBuffer(self);
        return 0;
    }
    size = WM_GetMPReceiveBufferSize();
    wm->recvSize = size;
    if (size == 0 || size > 0x400) {
        Knife_Comm_WirelessManager_deleteMPBuffer(self);
        return 0;
    }
    allocator = (WmAllocatorIface *)wm->allocator;
    wm->recvBuf = allocator->allocate(size, 0x20);
    if (wm->recvBuf != NULL) {
        return 1;
    }
    OS_Terminate();
    Knife_Comm_WirelessManager_deleteMPBuffer(self);
    return 0;
}

// WirelessManager::deleteMPBuffer (0x02092528): frees the send and receive buffers through the allocator (slot 1) and
// clears their pointers and sizes.
void Knife_Comm_WirelessManager_deleteMPBuffer(void *self) {
    WirelessManagerWork *wm;
    void *recv;

    wm = (WirelessManagerWork *)self;
    if (wm->sendBuf != NULL) {
        ((WmAllocatorIface *)wm->allocator)->deallocate(wm->sendBuf);
    }
    recv = wm->recvBuf;
    wm->sendBuf = NULL;
    wm->sendSize = 0;
    if (recv != NULL) {
        ((WmAllocatorIface *)wm->allocator)->deallocate(recv);
    }
    wm->recvBuf = NULL;
    wm->recvSize = 0;
}

// Knife::Comm::WirelessManager::stepNextChannel() (0x02092590). Finds the lowest allowed channel at or above the current
// channel index (channel) in the channel mask (channelMask, 16 bits): channel becomes its bit number plus one, or 0 when no
// allowed channel is left. The lowest set bit is found with clz (x & ~x-1 gives the bits below it), which has no C form
// here, so the whole body is written in ARM assembly.

// Register use: r0 = manager, r2 = manager + 0x1000 (the channel index at +0x1cbc), r1 = channel mask (+0x1cce).
asm void Knife_Comm_WirelessManager_stepNextChannel(void *self) {
    add r2, r0, #0x1000
    ldr r1, [r2, #0xcbc]
    mov r3, #0x1
    mov r3, r3, lsl r1
    add r1, r0, #0x1c00
    sub r3, r3, #0x1
    ldrh ip, [r1, #0xce]
    mvn r3, r3
    mov r1, r3, lsl #0x10
    ands r1, ip, r1, lsr #0x10
    moveq r0, #0x0
    streq r0, [r2, #0xcbc]
    bxeq lr
    mvn r2, r1
    sub r1, r1, #0x1
    and r1, r2, r1
    clz r1, r1
    rsb r1, r1, #0x20
    add r1, r1, #0x1
    add r0, r0, #0x1000
    str r1, [r0, #0xcbc]
    bx lr
}

// Knife::Comm::WirelessManager::appendScanResult (0x020925e8): builds a ParentInfo from the bss description. When an
// entry with the same BSSID exists it is updated, otherwise the first empty entry is filled. In scan mode only valid
// Four Swords parents are taken.
void Knife_Comm_WirelessManager_appendScanResult(void *self, void *bssDesc, s32 linkLevel) {
    WirelessManagerWork *work = (WirelessManagerWork *)self;
    Knife::Comm::ParentInfo info;
    Knife::Comm::ParentInfo *entries;
    s32 emptySlot;
    s32 i;
    u8 *entryBssid;
    u8 bssid0, bssid1, bssid2, bssid3, bssid4, bssid5;
    BOOL same;

    info.vtbl = Knife_Comm_ParentInfo_vtable;
    info.cleanup();
    Knife_Comm_ParentInfo_setBssDesc(&info, (const WMBssDesc *)bssDesc, linkLevel);
    emptySlot = -1;
    if (work->scanMode != 0) {
        if (!info.isValid()) {
            return;
        }
        if ((info.bssDesc.gameInfo.attribute & 1) == 0) {
            return;
        }
        if ((info.bssDesc.gameInfo.attribute & 2) != 0 || info.bssDesc.gameInfo.ggid != 0x800602) {
            return;
        }
    }
    bssid0 = info.bssDesc.bssid[0];
    bssid1 = info.bssDesc.bssid[1];
    bssid2 = info.bssDesc.bssid[2];
    bssid3 = info.bssDesc.bssid[3];
    bssid4 = info.bssDesc.bssid[4];
    bssid5 = info.bssDesc.bssid[5];
    for (i = 0; i < 16; i++) {
        if (work->parents[i].emptyFlag != 0) {
            if (emptySlot < 0) {
                emptySlot = i;
            }
        } else {
            entries = work->parents;
            entryBssid = entries[i].bssDesc.bssid;
            same = entryBssid[0] == bssid0 && entryBssid[1] == bssid1 && entryBssid[2] == bssid2 &&
                   entryBssid[3] == bssid3 && entryBssid[4] == bssid4 && entryBssid[5] == bssid5;
            if (same) {
                Knife_Comm_ParentInfo_setBssDesc(&entries[i], (const WMBssDesc *)bssDesc, linkLevel);
                return;
            }
        }
    }
    if (emptySlot < 0) {
        return;
    }
    Knife_Comm_ParentInfo_setBssDesc(&work->parents[emptySlot], (const WMBssDesc *)bssDesc, linkLevel);
}

// WirelessManager::handleResult (0x02092758): handles the result of a WM call with code (the WM status) and flag. Codes
// 3, 4 and 6 reset the manager (internalReset), code 8 moves the state to 15 with the timer cleared, code 1 resets only
// when flag is set. Returns TRUE for any other code.
BOOL Knife_Comm_WirelessManager_handleResult(void *self, s32 code, s32 flag, const char *name) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)self;
    if (code == 6 || (u32)(code - 3) <= 1) {
        Knife_Comm_WirelessManager_internalReset(self);
        return 0;
    }
    if (code == 8) {
        wm->state = 15;
        wm->stateStep = 0;
        return 0;
    }
    if (code == 1) {
        if (flag != 0) {
            Knife_Comm_WirelessManager_internalReset(self);
        }
        return 0;
    }
    return 1;
}

// WirelessManager::checkCallbackResult (0x020927c0): checks a callback result. Error codes 3, 4 and 6 set the timer to
// -999 and return FALSE; code 8 sets it to -1000 and returns FALSE; any other code returns TRUE and leaves the timer.
BOOL Knife_Comm_WirelessManager_checkCallbackResult(void *self, void *result) {
    WirelessManagerWork *wm;
    WmCallbackHead *head;
    u16 code;

    wm = (WirelessManagerWork *)self;
    head = (WmCallbackHead *)result;
    code = head->errCode;
    if (code == 6 || (u16)(code + 0xfffd) <= 1) {
        wm->stateStep = -999;
        return 0;
    }
    if (code == 8) {
        wm->stateStep = -1000;
        return 0;
    }
    return 1;
}

// Knife::Comm::WirelessManager::internalReset() (0x02092820): resets the manager back to an idle state. When the
// state is already below 2 it terminates; otherwise it ends any sharing session and resets through the SDK, then
// moves to state 0xd.

BOOL Knife_Comm_WirelessManager_internalReset(void *self) {
    WmInterruptSection section;
    WirelessManagerWork *wm = (WirelessManagerWork *)self;

    wm->callPending = 0;
    if (wm->state < 2) {
        OS_Terminate();
        wm->state = 0xe;
        wm->stateStep = 0;
        return FALSE;
    }
    if (wm->state == 8 || wm->state == 0xb) {
        WM_EndDataSharing(&((WirelessManagerWork *)self)->dataSharing);
    }
    if (!Knife_Comm_WirelessManager_handleResult(self, WM_Reset(Knife_Comm_WirelessManager_callback_WM_Reset), 0, wmInternalResetName)) {
        wm->state = 0xe;
        wm->stateStep = 0;
        return FALSE;
    }
    wm->state = 0xd;
    wm->stateStep = 0;
    wm->callPending = 1;
    return TRUE;
}

// Empty update state 0 (0x02092940): nothing to do in the off state.
void Knife_Comm_WirelessManager_update_empty0(void *self) {
}

// Knife::Comm::WirelessManager state update functions (plain names, self is the manager). The state machine is kept in
// WirelessManagerWork: state (0x1cc4), timer (0x1cd8, the step inside a state) and the controller flag (0x1cdc).

// update_off2idle: powers the wireless hardware on, step by step (timer 1 starts WM_PowerOn).
void Knife_Comm_WirelessManager_update_off2idle(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    u32 code;

    switch (w->stateStep) {
    case 0:
    case 2:
    case 4:
        break;
    case 1:
        code = WM_PowerOn((void *)Knife_Comm_WirelessManager_callback_WM_Enable);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmPowerOnName) != 0) {
            w->stateStep = 2;
        }
        break;
    case 3:
        w->state = 2;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    case 5:
        w->state = 0;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    }
}

// update_idle: refreshes the allowed channel mask.
void Knife_Comm_WirelessManager_update_idle(void *self) {
    ((WirelessManagerWork *)self)->channelMask = WM_GetAllowedChannel();
}

// update_idle2off: powers the wireless hardware off, step by step (timer 1 starts WM_PowerOff, timer 3 WM_Disable).
void Knife_Comm_WirelessManager_update_idle2off(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    u32 code;

    switch (w->stateStep) {
    case 0:
    case 2:
    case 4:
        break;
    case 1:
        code = WM_PowerOff((void *)Knife_Comm_WirelessManager_callback_WM_PowerOffStep);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmStatePowerOffName) != 0) {
            w->stateStep = 2;
        }
        break;
    case 3:
        code = WM_Disable((void *)Knife_Comm_WirelessManager_callback_WM_ResetStep);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmDisableName) != 0) {
            w->stateStep = 4;
        }
        break;
    case 5:
        w->state = 0;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    }
}

// Named after the state it leaves (state 4 to state 5): counts the timer down and starts the scan (0x02092aac).
void Knife_Comm_WirelessManager_update_waitScan(void *self) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)self;
    if (wm->stateStep == 0) {
        return;
    }
    if (wm->stateStep == 1) {
        wm->state = 5;
        wm->stateStep = 0;
        wm->callPending = 0;
    }
}

// Knife::Comm::WirelessManager::update_scan() (0x02092ad8): state 5 (scanning). Unless a scan call is pending (timer 1) it
// takes the largest linkLevel of the 16 parent entries, then either ends the scan (when requestEndScan set the flag; state 6)
// or starts the next one with WM_StartScanEx (state 5, timer 1). A failing call resets the manager.
void Knife_Comm_WirelessManager_update_scan(void *self) {
    WirelessManagerWork *wm = (WirelessManagerWork *)self;
    s32 i;
    s32 code;

    if (wm->stateStep == 1) {
        return;
    }
    wm->maxLevel = i = 0;
    for (; i < 16; i++) {
        if (wm->maxLevel < wm->parents[i].linkLevel) {
            wm->maxLevel = wm->parents[i].linkLevel;
        }
    }
    i = 0;
    if (wm->endScanRequest != 0) {
        wm->endScanRequest = i;
        code = WM_EndScan((void *)Knife_Comm_WirelessManager_callback_WM_StepTimer);
        if (!Knife_Comm_WirelessManager_handleResult(self, code, i, wmEndScanName)) {
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        }
        wm->state = 6;
        wm->callPending = 1;
        wm->stateStep = i;
    } else {
        code = WM_StartScanEx((void *)Knife_Comm_WirelessManager_callback_WM_StartScanEx, &wm->scanParam);
        if (!Knife_Comm_WirelessManager_handleResult(self, code, i, wmRestartScanExName)) {
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        }
        wm->state = 5;
        wm->stateStep = 1;
        wm->callPending = i;
    }
}

// update_scan2idle: the scan step (timer 1) returns to idle with state 2 and clears the flag.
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
                self, WM_SetParentParameter((void *)Knife_Comm_WirelessManager_callback_WM_StepTimer2, &wm->parentParam), 0,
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

// Knife::Comm::WirelessManager::update_parent() (0x02092e0c): the parent state step, run from update() in state 8. At timer 0
// it clears the slot table (+0x1c5c, 16 words) and the link mask, starts the data sharing step (WM_StepDataSharing) and
// records the result with handleResult. A failed result sets the timer to 1. Otherwise the link mask is copied from the
// received data and each linked slot gets the shared data address (WM_GetSharedDataAddress). At timer 1 the manager is
// reset (internalReset).

void Knife_Comm_WirelessManager_update_parent(void *self) {
    WirelessManagerWork *wm;
    s32 result;
    s32 ret;
    u16 i;

    WM_GetConnectedAIDs();
    wm = (WirelessManagerWork *)self;
    switch (wm->stateStep) {
    case 0:
        MI_CpuFill8(wm->sharedData, 0, 0x40);
        wm->receivedAidMask = 0;
        result = WM_StepDataSharing(&wm->dataSharing, &wm->sendAids, &wm->recvData);
        ret = Knife_Comm_WirelessManager_handleResult(self, result, 0, wmParentDataSharingName);
        if (ret == 0) {
            wm->stateStep = 1;
            return;
        }
        if (result == 5) {
            wm->noDataFlag = 1;
            return;
        }
        wm->receivedAidMask = wm->recvData.sentBitmap;
        for (i = 0; i < wm->parentParam.maxEntry + 1; i++) {
            if (wm->receivedAidMask & (1 << i)) {
                wm->sharedData[i] = (u32)WM_GetSharedDataAddress(&wm->dataSharing, &wm->recvData, i);
            }
        }
        return;
    case 1:
        Knife_Comm_WirelessManager_internalReset(self);
        return;
    }
}

// update_parent2idle: step 1 ends the parent (WM_EndParent) and step 3 clears the child entries, like update_reset.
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

// Knife::Comm::WirelessManager::update_idle2child() (0x02092fd8): the idle-to-child step, run by the timer at +0x1cd8.
// Step 1 allocates the MP buffers and starts the MP connection (WM_StartMP); a successful start moves the timer to 2,
// otherwise the manager is reset. Step 3 records the connected AIDs and the own AID in the link mask (+0x1cde), moves to
// the child state (11) and clears the timer and the controller flag.

void Knife_Comm_WirelessManager_update_idle2child(void *self) {
    WirelessManagerWork *wm;
    s32 ret;

    wm = (WirelessManagerWork *)self;
    switch (wm->stateStep) {
    case 0:
    case 2:
        break;
    case 1:
        if (Knife_Comm_WirelessManager_allocMPBuffer(self) != 0) {
            ret = Knife_Comm_WirelessManager_handleResult(self, WM_StartMP((void *)Knife_Comm_WirelessManager_callback_WM_StartMP, wm->recvBuf, (u16)wm->recvSize, wm->sendBuf, (u16)wm->sendSize, 1), 0, wmChildStartMpName);
            if (ret != 0) {
                wm->stateStep = 2;
                return;
            }
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        } else {
            Knife_Comm_WirelessManager_internalReset(self);
            return;
        }
    case 3:
        wm->connectedAids = (u16)(WM_GetConnectedAIDs() | (1 << WM_GetAID()));
        wm->state = 11;
        wm->stateStep = 0;
        wm->callPending = 0;
        break;
    }
}

// Knife::Comm::WirelessManager::update_child() (0x020930d8): the child state step. At timer 0 it clears the slot table (+0x1c5c)
// and the link mask, starts the data sharing step (WM_StepDataSharing) and records the result. A failed result sets the timer
// to 1; result 5 sets the flag at +0x1cdd. Otherwise the link mask is copied and each linked slot gets its shared data address;
// the first slot's link word then goes to +0x1cde. At timer 1 the manager is reset (internalReset).

void Knife_Comm_WirelessManager_update_child(void *self) {
    WirelessManagerWork *wm;
    s32 result;
    s32 ret;
    u16 i;

    wm = (WirelessManagerWork *)self;
    switch (wm->stateStep) {
    case 0:
        MI_CpuFill8(wm->sharedData, 0, 0x40);
        wm->receivedAidMask = 0;
        result = WM_StepDataSharing(&wm->dataSharing, &wm->sendAids, &wm->recvData);
        ret = Knife_Comm_WirelessManager_handleResult(self, result, 0, wmChildDataSharingName);
        if (ret == 0) {
            wm->stateStep = 1;
            return;
        }
        if (result == 5) {
            wm->noDataFlag = 1;
            return;
        }
        wm->receivedAidMask = wm->recvData.sentBitmap;
        for (i = 0; i < wm->parentParam.maxEntry + 1; i++) {
            if (wm->receivedAidMask & (1 << i)) {
                wm->sharedData[i] = (u32)WM_GetSharedDataAddress(&wm->dataSharing, &wm->recvData, i);
            }
        }
        if (wm->sharedData[0] != 0) {
            wm->connectedAids = *(u16 *)wm->sharedData[0];
        }
        return;
    case 1:
        Knife_Comm_WirelessManager_internalReset(self);
        return;
    }
}

// update_child2idle: step 1 disconnects the child (WM_Disconnect) and step 3 returns to the off state.
void Knife_Comm_WirelessManager_update_child2idle(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    u32 code;

    switch (w->stateStep) {
    case 0:
    case 2:
        break;
    case 1:
        Knife_Comm_WirelessManager_deleteMPBuffer(self);
        code = WM_Disconnect((void *)Knife_Comm_WirelessManager_callback_WM_StepTimer4, 0);
        if (Knife_Comm_WirelessManager_handleResult(self, code, 0, wmDisconnectName) != 0) {
            w->stateStep = 2;
        } else {
            Knife_Comm_WirelessManager_internalReset(self);
        }
        break;
    case 3:
        w->state = 2;
        w->stateStep = 0;
        w->callPending = 0;
        break;
    }
}

// update_reset: once the timer reaches 9999, clears the 15 child entries (stride 0x28 from +0x1a04) and returns to the
// off state (state 2, timer 0, flag 0).
void Knife_Comm_WirelessManager_update_reset(void *self) {
    WirelessManagerWork *w = (WirelessManagerWork *)self;
    s32 i;
    u8 *child;

    if (w->stateStep != 9999) {
        return;
    }
    child = (u8 *)self + 0x204;
    child = child + 0x1800;
    for (i = 0; i < 15; i++) {
        Knife_Comm_ChildInfo_cleanup(child + i * 0x28);
    }
    w->state = 2;
    w->stateStep = 0;
    w->callPending = 0;
}

// Empty update states 14 and 15 (0x020932f4, 0x020932f8).
void Knife_Comm_WirelessManager_update_empty14(void *self) {
}

void Knife_Comm_WirelessManager_update_empty15(void *self) {
}

// Callbacks of the WirelessManager's SDK calls. Each one takes the WM callback result, gets the manager singleton and
// moves the timer (0x1cd8) or the state according to the error code.

// WirelessManager::callback_WM_EnableStep (0x020932fc): on success the timer counts up, on error it is set to 5.
void Knife_Comm_WirelessManager_callback_WM_EnableStep(void *result) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    if (((WmCallbackHead *)result)->errCode == 0) {
        wm->stateStep = wm->stateStep + 1;
    } else {
        wm->stateStep = 5;
    }
}

// WirelessManager::callback_WM_ResetStep (0x02093340): on success the timer counts up, on error it is set to -999.
void Knife_Comm_WirelessManager_callback_WM_ResetStep(void *result) {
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

// WirelessManager::callback_WM_Enable (0x0209338c): on success stores the allowed channels (WM_GetAllowedChannel); if no
// channel is allowed the timer is set to 5. The timer counts up in both cases.
void Knife_Comm_WirelessManager_callback_WM_Enable(void *result) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    if (((WmCallbackHead *)result)->errCode == 0) {
        wm->channelMask = WM_GetAllowedChannel();
        if (wm->channelMask == 0) {
            wm->stateStep = 5;
        }
        wm->stateStep = wm->stateStep + 1;
    } else {
        wm->stateStep = 5;
    }
}

// WirelessManager::callback_WM_PowerOffStep (0x020933fc): same shape as callback_WM_ResetStep.
void Knife_Comm_WirelessManager_callback_WM_PowerOffStep(void *result) {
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

// WirelessManager::callback_WM_Reset (0x02093448): by error code: 0 counts the timer up (or sets it to 9999 in state 13),
// 1 sets it to -999, 8 sets it to -1000, anything else terminates the program.
void Knife_Comm_WirelessManager_callback_WM_Reset(void *result) {
    WirelessManagerWork *wm;
    u16 errCode;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    errCode = ((WmCallbackHead *)result)->errCode;
    switch (errCode) {
    case 0:
        if (wm->state == 13) {
            wm->stateStep = 9999;
            return;
        }
        wm->stateStep = wm->stateStep + 1;
        return;
    case 1:
        wm->stateStep = -999;
        return;
    case 8:
        wm->stateStep = -1000;
        return;
    default:
        OS_Terminate();
        wm->stateStep = -999;
        return;
    }
}

// WirelessManager::callback_WM_StartScanEx (0x020934dc, invented name): on a scan result list (state 5) appends each
// BSS description with its link level, then counts the timer up. Error 1 sets the timer to -999; state 4 counts it up.
typedef struct WmScanCallback {
    u16 apiId;              // 0
    u16 errCode;            // 2
    u8 unk_4[4];
    u16 scanState;          // 8: 4 done, 5 list ready
    u8 unk_a[4];
    u16 bssCount;           // 0xe
    void *bssDesc[16];      // 0x10
    u16 linkLevel[16];      // 0x50
} WmScanCallback;

void Knife_Comm_WirelessManager_callback_WM_StartScanEx(void *result) {
    WirelessManagerWork *wm;
    WmScanCallback *scan;
    s32 count;
    s32 i;

    scan = (WmScanCallback *)result;
    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    if (scan->errCode == 1) {
        wm->stateStep = -999;
        return;
    }
    if (scan->scanState == 4) {
        wm->stateStep = wm->stateStep + 1;
        return;
    }
    if (scan->scanState != 5) {
        return;
    }
    count = scan->bssCount;
    for (i = 0; i < count; i++) {
        Knife_Comm_WirelessManager_appendScanResult(wm, scan->bssDesc[i], scan->linkLevel[i]);
    }
    wm->stateStep = wm->stateStep + 1;
}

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

// ChildInfo entries of the WirelessManager (15 entries of 0x28 bytes at 0x1a04).
extern "C" void Knife_Comm_ChildInfo_setup(void *child, u16 aid, const u8 *a, const u8 *b);

// WM callback result for the child entry events: the event kind at 8, data at 0xa, the entry index at 0x10 and data at 0x14.
typedef struct WmChildCallback {
    u16 apiId;
    u16 errCode;
    u8 unk_4[4];
    u16 kind;
    u8 data1[6];
    u16 index;
    u8 unk_12[2];
    u8 data2[16];
} WmChildCallback;

// WirelessManager::callback_WM_ChildEntry (0x02093690, invented name): an error code 1 sets the timer to -999. Kind 0
// counts the timer up, kind 7 sets up child entry (index - 1) and kinds 9 and 26 clean it up. Other kinds do nothing.
void Knife_Comm_WirelessManager_callback_WM_ChildEntry(void *result) {
    WirelessManagerWork *wm;
    WmChildCallback *cb;
    s32 kind;

    cb = (WmChildCallback *)result;
    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        return;
    }
    if (cb->errCode == 1) {
        wm->stateStep = -999;
        return;
    }
    kind = cb->kind;
    switch (kind) {
    case 0:
        wm->stateStep = wm->stateStep + 1;
        return;
    case 7:
        Knife_Comm_ChildInfo_setup(&wm->children[cb->index - 1], cb->index, cb->data1, cb->data2);
        return;
    case 9:
        Knife_Comm_ChildInfo_cleanup(&wm->children[cb->index - 1]);
        return;
    case 26:
        Knife_Comm_ChildInfo_cleanup(&wm->children[cb->index - 1]);
        return;
    default:
        return;
    }
}

// WirelessManager callback at 0x0209377c (invented name): on success the timer counts up, on error it is set to -999.
void Knife_Comm_WirelessManager_callback_WM_StepTimer3(void *result) {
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

// WirelessManager::callback_WM_StartConnect(void*) (0x020937c8): sets the connect phase (+0x1ce4) and the timer (+0x1cd8) from
// the event kind of the WM_StartConnect result. A failed result check gives phase 5, an error code of 1 phase 5 with
// timer -999. Kind 6 maps error 11 to phase 3 and error 12 to phase 2 (both with timer -999), kind 7 counts the timer up,
// kind 9 gives phase 3 for a parameter of 0x13 and phase 4 otherwise (timer -999), kind 0x1a gives phase 4.
void Knife_Comm_WirelessManager_callback_WM_StartConnect(void *result) {
    WirelessManagerWork *wm;
    WmConnectResult *cb = (WmConnectResult *)result;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        wm->connectPhase = 5;
        return;
    }
    if (cb->errCode == 1) {
        wm->connectPhase = 5;
        wm->stateStep = -999;
        return;
    }
    switch (cb->kind) {
    case 6:
        switch (cb->errCode) {
        case 0:
            return;
        case 11:
            wm->connectPhase = 3;
            wm->stateStep = -999;
            return;
        case 12:
            wm->connectPhase = 2;
            wm->stateStep = -999;
            return;
        }
        return;
    case 7:
        wm->stateStep = wm->stateStep + 1;
        return;
    case 9:
        if (cb->param == 0x13) {
            wm->connectPhase = 3;
        } else {
            wm->connectPhase = 4;
        }
        wm->stateStep = -999;
        return;
    case 26:
        wm->connectPhase = 4;
        return;
    default:
        return;
    }
}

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

// WirelessManager::callback_WM_StartMP(void*) (0x02093930): a failed result check gives connect phase 5, an error code of 1
// phase 5 with timer -999. When the MP session is up (kind 10, no error) it starts the data sharing for the players
// (mask (1 << (player count word at 0x1b0 + 1)) - 1, length from 0x1cd4) and moves to phase 1 with the timer counting up, or
// to phase 5 with timer -999 when the call fails.
void Knife_Comm_WirelessManager_callback_WM_StartMP(void *result) {
    WirelessManagerWork *wm;
    WmStartMPResult *cb = (WmStartMPResult *)result;
    s32 code;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    if (Knife_Comm_WirelessManager_checkCallbackResult(wm, result) == 0) {
        wm->connectPhase = 5;
        return;
    }
    if (cb->errCode == 1) {
        wm->connectPhase = 5;
        wm->stateStep = -999;
        return;
    }
    if (cb->kind == 10 && cb->errCode == 0) {
        code = WM_StartDataSharing(&wm->dataSharing, 0xc, (1 << (wm->parentParam.maxEntry + 1)) - 1, wm->childDataSize, 1);
        if (Knife_Comm_WirelessManager_handleResult(wm, code, 0, wmStartDataSharingName)) {
            wm->connectPhase = 1;
            wm->stateStep = wm->stateStep + 1;
        } else {
            wm->connectPhase = 5;
            wm->stateStep = -999;
        }
    }
}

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

// Knife::Comm::InterruptDisabledSection::~InterruptDisabledSection (deleting dtor, 0x02093b00): restores the interrupt
// master enable (REG_IME) saved in the section at +0x04, then frees the block. The read of REG_IME is kept (volatile).

#define REG_IME (*(volatile u16 *)0x04000208)

typedef struct InterruptDisabledSectionFields {
    void *vtbl;
    u32 savedIme; // 0x04
} InterruptDisabledSectionFields;

void *Knife_Comm_InterruptDisabledSection_dtor_InterruptDisabledSection_093b00(void *self) {
    ((InterruptDisabledSectionFields *)self)->vtbl = Knife_InterruptDisabledSection_vtable;
    (void)REG_IME;
    REG_IME = ((InterruptDisabledSectionFields *)self)->savedIme;
    operator delete(self);
    return self;
}

// Deleting destructors of Knife::Comm::ChildInfo (0x02093b34) and ParentInfo (0x02093b48): each frees the block.

void *Knife_Comm_ChildInfo_dtor_ChildInfo(void *self) {
    operator delete(self);
    return self;
}

void *Knife_Comm_ParentInfo_dtor_ParentInfo(void *self) {
    operator delete(self);
    return self;
}
