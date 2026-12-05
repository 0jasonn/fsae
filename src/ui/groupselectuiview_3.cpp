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

    manager = func_020909c8();
    for (i = 0; i < roomCount; i++) {
        rooms[i]->unk_0c = 0;
    }
    scanCount = Knife_Comm_WirelessManager_getMaxParents(manager);
    for (scanIndex = 0; scanIndex < scanCount; scanIndex++) {
        scanResult = (void *)((Knife::Comm::WirelessManager *)(manager))->getScanResult(scanIndex);
        if (scanResult != NULL) {
            players = ((const Knife::Comm::ParentInfo *)scanResult)->getCurrentPlayers();
            infoSize = ((const Knife::Comm::ParentInfo *)scanResult)->getUserGameInfoSize();
            info = (const u16 *)((const Knife::Comm::ParentInfo *)scanResult)->getUserGameInfo();
            addRoomPane((u8 *)scanResult + 8, info, infoSize, (u8)players, *(u32 *)((u8 *)scanResult + 0xc8) & 0xff);
        }
    }
    for (i = 0; i < roomCount; i++) {
        if (rooms[i]->unk_0c == 0) {
            removeRoomPane(rooms[i]);
        }
    }
}
