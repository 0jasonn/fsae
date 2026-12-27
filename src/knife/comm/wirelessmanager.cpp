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

// Returns the singleton, constructing it on the first call (in the original a static local of
// WirelessManager::getInstance).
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

// Once per frame, with interrupts off: resets the manager when stateStep is -999 (goes to state 15 on -1000), runs the
// update function of state and, from state 2 up, counts down the parent entries' time to live.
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

// Returns state, read with interrupts off.
s32 WirelessManager::getState() const {
    InterruptDisabledSection section;
    return state;
}

}
}

// Returns callPending: a WM call has not finished yet.
s32 Knife_Comm_WirelessManager_isCallPending(void *manager) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)manager;
    return wm->callPending;
}

// Knife::Comm::WirelessManager::turnOn / turnOff / reset (0x02090ed8..0x020912a4). Each runs with
// interrupts disabled (WmInterruptSection), rejects an unexpected state, performs the SDK call through
// handleResult, and moves to the next state.

// Starts enabling the wireless hardware from state 0. Returns TRUE when the call was issued.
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

// Starts switching the wireless hardware off: a power off from state 2, else a WM reset first. Returns TRUE when the
// call was issued.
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

// Ends data sharing and resets the wireless library (state 13). Returns TRUE when the call was issued.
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

// From state 2 (idle) or 5 (scanning), with channels allowed: fills the scan parameters (the given BSSID or broadcast)
// and starts WM_StartScanEx; on success goes to state 4 with stateStep cleared. Runs with interrupts disabled.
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
// saved and restored directly). While scanning (state 5) sets endScanRequest and returns TRUE.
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

class StartSection {
public:
    inline StartSection(void) { vtbl = Knife_InterruptDisabledSection_vtable; saved = WM_REG_IME; }
    inline void disable(void) { saved = WM_REG_IME; WM_REG_IME = 0; }
    inline ~StartSection(void) { vtbl = Knife_InterruptDisabledSection_vtable; u16 s = saved; (void)WM_REG_IME; WM_REG_IME = s; }
    void *vtbl;
    u32 saved;
};
// From idle (state 2): takes the lowest allowed channel, starts the channel measurement, fills the game info and parent
// parameters and goes to state 7.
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

// Ends the parent session (state 8): stops data sharing and MP and goes to state 9.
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

// Ends the child session (state 0xb): stops data sharing and MP and goes to state 0xc.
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

extern "C" {
s32 Knife_Comm_WirelessManager_getConnectResult(void *self);
}

// Returns 0xff while connecting (state 10), 1 once connected (state 11), connectPhase in state 2, else 0.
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

// Returns parent entry index, or 0 when it is empty.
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

// As a parent (state 8) with no call pending: stores flag in entryFlag and starts WM_SetEntry. Runs with interrupts
// disabled.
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

// As parent: refills the "KNF" game info with the user value and link level and sends it with WM_SetGameInfo. This file
// also gets an out-of-line copy of the WmInterruptSection destructor.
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

// Returns the size of one player's shared data in state 8 or 11, else 0.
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

// Returns player index's shared data (after its 4 byte head) in state 8 or 11, else 0.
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

// Returns receivedAidMask in state 8 or 11, else 0.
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

// Returns the own AID in state 8 or 11, else -1.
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

// Constructor of ParentInfo: sets the vtable and cleans the entry. Plain function taking self.
void *Knife_Comm_ParentInfo_ParentInfo(void *self) {
    Knife::Comm::ParentInfo *info;

    info = (Knife::Comm::ParentInfo *)self;
    info->vtbl = (void *)Knife_Comm_ParentInfo_vtable;
    info->cleanup();
    return self;
}

extern char Knife_Comm_ChildInfo_vtable[]; // ChildInfo vtable (rodata)

// Constructor of ChildInfo: sets the vtable and cleans the entry. Plain function taking self.
void *Knife_Comm_ChildInfo_ChildInfo(void *self) {
    *(void **)self = Knife_Comm_ChildInfo_vtable;
    Knife_Comm_ChildInfo_cleanup(self);
    return self;
}

// Empty WirelessManager function (0x02092330, invented name).
void Knife_Comm_WirelessManager_noop_02092330(void) {
}

// Constructor: stores the vtable, constructs the 16 ParentInfo and 15 ChildInfo entries and clears the allocator.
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

// Handles the result code of a WM call: 3, 4 and 6 reset the manager, 8 goes to state 15 with stateStep cleared, 1
// resets only when flag is set; these return FALSE. Any other code returns TRUE.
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

// Checks a callback result: error codes 3, 4 and 6 set stateStep to -999 and 8 sets it to -1000 (both return FALSE);
// other codes return TRUE.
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

// Resets the WM library after a failure and goes to state 0xd (terminates when the state is below 2).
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

// Powers the wireless hardware on by stateStep: 1 calls WM_PowerOn, 3 enters idle (state 2), 5 (failure) returns to off
// (state 0).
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

// Powers the wireless hardware off by stateStep: 1 calls WM_PowerOff, 3 calls WM_Disable, 5 enters off (state 0).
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

// State 4: once the scan callback has set stateStep to 1, goes to state 5 (scanning).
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

// State 5, unless a scan call is pending (stateStep 1): records the largest link level of the parent entries, then ends
// the scan when requestEndScan asked for it (state 6) or starts the next one. A failing call resets the manager.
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

// Once stateStep is 1 (the end of the scan is confirmed), returns to idle (state 2).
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

// State 7, by stateStep: measures the channels and sets the parent parameters (1), starts the parent (3), allocates the
// MP buffers and starts MP (5), then enters state 8 (7); a failed call resets the manager.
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

// State 8: steps data sharing and records the received AIDs and each player's shared data; after a failure the next
// call resets the manager.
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

// Frees the MP buffers and ends the parent (stateStep 1), then clears the child entries and returns to idle (stateStep
// 3).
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

// State 10, by stateStep: allocates the MP buffers and starts MP (1), then records the connected AIDs and enters state
// 11 (3); a failure resets the manager.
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

// State 11: steps data sharing, records each player's shared data and takes connectedAids from the first one; after a
// failure the next call resets the manager.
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

// Frees the MP buffers and disconnects (stateStep 1), then returns to idle (stateStep 3).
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

// Once stateStep is 9999 (set by the reset callback), clears the 15 child entries and returns to idle (state 2).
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

// Empty update state 14.
void Knife_Comm_WirelessManager_update_empty14(void *self) {
}

// Empty update state 15.
void Knife_Comm_WirelessManager_update_empty15(void *self) {
}

// Callback: on success counts stateStep up, on error sets it to 5.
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

// Callback: on success counts stateStep up, on error sets it to -999.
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

// On success stores the allowed channels in channelMask (stateStep is set to 5 first when there are none) and counts
// stateStep up; on error sets it to 5.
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

// By error code: 0 counts stateStep up (or sets it to 9999 in state 13), 1 sets it to -999, 8 sets it to -1000,
// anything else terminates the program.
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

// Scan callback: appends each listed BSS description with its link level and counts stateStep up (also when a scan
// ends); error 1 sets it to -999. (Provisional name.)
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

// Callback: on success counts stateStep up, on error sets it to -999. (Provisional name.)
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

// On success keeps the channel with the lowest level so far (lowestBusyLevel and parentParam.channel) and counts
// stateStep up; an error sets it to -999.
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

// Callback: on success counts stateStep up, on error sets it to -999. (Provisional name.)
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

// Parent callback: error 1 sets stateStep to -999; kind 0 counts stateStep up, kind 7 sets up child entry (index - 1),
// kinds 9 and 26 clean it up. (Provisional name.)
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

// Callback: on success counts stateStep up, on error sets it to -999. (Provisional name.)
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

// Sets connectPhase and stateStep from the WM_StartConnect event: a failed check or error 1 gives phase 5; kind 6 gives
// phase 3 (error 11) or 2 (error 12), kind 7 counts stateStep up, kind 9 gives phase 3 (parameter 0x13) or 4, kind 26
// phase 4. Error 1 and kinds 6 (errors 11, 12) and 9 also set stateStep to -999.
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

// Callback: on success counts stateStep up, on error sets it to -999. (Provisional name.)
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

// When MP is up (kind 10, no error), starts data sharing for the players with childDataSize bytes each, sets
// connectPhase 1 and counts stateStep up. A failure sets connectPhase 5 (and stateStep -999 unless the callback check
// failed).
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

// Callback: on success counts stateStep up, on error sets it to -999. (Provisional name.)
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

// Clears callPending; on success copies entryFlag into parentParam.entryFlag, on error sets entryFlag back from it.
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

// Callback: clears callPending and checks the result. (Provisional name.)
void Knife_Comm_WirelessManager_callback_WM_ClearFlag(void *result) {
    WirelessManagerWork *wm;

    wm = (WirelessManagerWork *)Knife_Comm_WirelessManager_getInstance();
    wm->callPending = 0;
    (void)Knife_Comm_WirelessManager_checkCallbackResult(wm, result);
}

#define REG_IME (*(volatile u16 *)0x04000208)

typedef struct InterruptDisabledSectionFields {
    void *vtbl;
    u32 savedIme; // 0x04
} InterruptDisabledSectionFields;

// Deleting destructor: restores the saved REG_IME and frees the block (the read of REG_IME is kept, volatile).
void *Knife_Comm_InterruptDisabledSection_dtor_InterruptDisabledSection_093b00(void *self) {
    ((InterruptDisabledSectionFields *)self)->vtbl = Knife_InterruptDisabledSection_vtable;
    (void)REG_IME;
    REG_IME = ((InterruptDisabledSectionFields *)self)->savedIme;
    operator delete(self);
    return self;
}

// Deleting destructor of ChildInfo: frees the block.
void *Knife_Comm_ChildInfo_dtor_ChildInfo(void *self) {
    operator delete(self);
    return self;
}

// Deleting destructor of ParentInfo: frees the block.
void *Knife_Comm_ParentInfo_dtor_ParentInfo(void *self) {
    operator delete(self);
    return self;
}
