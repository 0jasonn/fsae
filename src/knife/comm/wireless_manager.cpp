#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_parentinfo.h"
#include "knife/comm/wireless_manager.h"
#include "sdk/wm/wm_system.h"
#include "engine/chain.h"

// WirelessManager singleton (0x020909c8) and its initializer with the allocator (0x02090a1c, 0x26c bytes). The object
// lives in bss at wirelessManagerInstance, its guard word is at data_021770bc + 4 (bit 0 set once constructed), and its
// destructor (0x020923b4) is registered with __register_global_object.

extern u32 data_021770bc[]; // guard word at +4 (bss)
extern u8 wirelessManagerDtorNode[];  // the handle passed to the exit registration (bss)
extern u8 wirelessManagerInstance[];  // the WirelessManager object (bss)

extern "C" void Knife_Comm_ChildInfo_cleanup(void *self);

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
