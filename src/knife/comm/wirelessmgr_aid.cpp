#include "engine/functions.h"
#include "knife/comm/wirelessmanager_connected_api.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wireless_manager_methods.h"
#include "sdk/wm/wm_system.h"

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
        return *(const u16 *)manager->connectedAids;
    }
    return 0;
}
