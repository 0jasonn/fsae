#include "engine/functions.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/groupselectuiview.h"
#include "knife/comm/comm_parentinfo.h"
#include "knife/comm/wireless_manager.h"

// Functions in this file (original names from the debug build):
//   groupSelectUIView::clearRoom (0x020b0d58)

// groupSelectUIView::clearRoom (0x020b0d58): forgets all rooms
void groupSelectUIView::clearRoom(void) {
    u32 i;

    roomCount = 0;
    for (i = 0; i < 4; i++) {
        slots[i].active = 0;
    }
}

// Functions in this file (original names from the debug build):
//   groupSelectUIView::updateScan (0x020b0d7c)

// groupSelectUIView::updateScan (0x020b0d7c): marks the rooms, adds every scan result as a room (the players and the
// game info of the scan result give the room its name), then removes the rooms that were not found again
void groupSelectUIView::updateScan(void) {
    void *manager;
    void *scanResult;
    const u16 *info;
    s32 players;
    s32 infoSize;
    s32 scanCount;
    s32 scanIndex;
    u32 i;

    manager = Knife_Comm_WirelessManager_getInstance();
    for (i = 0; i < roomCount; i++) {
        rooms[i]->isSeen = 0;
    }
    scanCount = Knife_Comm_WirelessManager_getMaxParents(manager);
    for (scanIndex = 0; scanIndex < scanCount; scanIndex++) {
        scanResult = (void *)((Knife::Comm::WirelessManager *)(manager))->getScanResult(scanIndex);
        if (scanResult != NULL) {
            players = ((const Knife::Comm::ParentInfo *)scanResult)->getCurrentPlayers();
            infoSize = ((const Knife::Comm::ParentInfo *)scanResult)->getUserGameInfoSize();
            info = (const u16 *)((const Knife::Comm::ParentInfo *)scanResult)->getUserGameInfo();
            addRoomPane((u8 *)scanResult + 8, info, infoSize, (u8)players, ((const Knife::Comm::ParentInfo *)scanResult)->linkLevel & 0xff);
        }
    }
    for (i = 0; i < roomCount; i++) {
        if (rooms[i]->isSeen == 0) {
            removeRoomPane(rooms[i]);
        }
    }
}

static inline BOOL isSameRoomId(const u8 *a, const u8 *b) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3] && a[4] == b[4] && a[5] == b[5];
}

// groupSelectUIView::wirelessStartAsChild() (0x020b0e84): looks for the parent of the selected room in the scan results;
// when found, ends the scan and keeps it as the connection target
BOOL groupSelectUIView::wirelessStartAsChild(void) {
    void *manager = Knife_Comm_WirelessManager_getInstance();
    ((Knife::Comm::WirelessManager *)manager)->getState();
    RoomInfo room = *rooms[selectedRoom];
    s32 count = Knife_Comm_WirelessManager_getMaxParents(manager);
    const Knife::Comm::ParentInfo *parent = NULL;
    for (s32 i = 0; i < count; i++) {
        parent = ((Knife::Comm::WirelessManager *)manager)->getScanResult(i);
        if (parent == NULL) {
            continue;
        }
        if (isSameRoomId(parent->bssDesc.bssid, room.id)) {
            break;
        }
    }
    if (parent == NULL) {
        return FALSE;
    }
    Knife_Comm_WirelessManager_requestEndScan(manager);
    connectTarget = parent;
    return TRUE;
}
