#include "engine/functions.h"
#include "knife/subtask/subtask.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/groupselectuiview.h"

// Functions in this file (original names from the debug build):
//   groupSelectUIView::getNumOfRoom (0x020b07bc)

// groupSelectUIView::getNumOfRoom (0x020b07bc): number of rooms at the start of the list that are still in use
// (state above 8); the count stops at the first room that is not
s32 groupSelectUIView::getNumOfRoom(void) const {
    s32 count;
    u32 i;

    count = 0;
    for (i = 0; i < roomCount; i++) {
        if (rooms[i]->state <= 8) {
            break;
        }
        count++;
    }
    return count;
}

// Functions in this file (original names from the debug build):
//   groupSelectUIView::addRoomPane (0x020b0800)

// groupSelectUIView::addRoomPane (0x020b0800): updates the room with the same id, or takes the first free slot for a
// new room (copies its name, draws it and appends it to the list), then sorts the list
void groupSelectUIView::addRoomPane(const u8 *id, const u16 *name, u32 nameBytes, u8 nameIndex, u32 sortKey) {
    RoomUiIndexTable uiIndex;
    RoomInfo *room;
    RoomInfo *slot;
    u32 i;
    u32 index;
    BOOL same;

    uiIndex = groupSelRoomUiIndexTable;
    for (i = 0; i < roomCount; i++) {
        room = rooms[i];
        same = room->id[0] == id[0] && room->id[1] == id[1] && room->id[2] == id[2] && room->id[3] == id[3] &&
            room->id[4] == id[4] && room->id[5] == id[5];
        if (same) {
            room->sortKey = sortKey;
            room->isSeen = 1;
            room->state++;
            if (room->nameIndex != nameIndex) {
                room->nameIndex = nameIndex;
                redrawText(room, i);
            }
            return;
        }
    }
    for (i = 0; i < 4; i++) {
        if (slots[i].active == 0) {
            slot = &slots[i];
            slot->active = 1;
            slot->id[0] = id[0];
            slot->id[1] = id[1];
            slot->id[2] = id[2];
            slot->id[3] = id[3];
            slot->id[4] = id[4];
            slot->id[5] = id[5];
            MI_CpuFill8(slot->name, 0, 0xe);
            MI_CpuCopy8(name, slot->name, nameBytes);
            slot->nameIndex = nameIndex;
            slot->sortKey = sortKey;
            slot->uiIndex = uiIndex.uiIndex[i];
            slot->unk_0b = 0;
            slot->paneNo = i * 2;
            slot->isSeen = 1;
            slot->state = 0;
            redrawText(slot, roomCount);
            index = roomCount;
            roomCount = index + 1;
            rooms[index] = slot;
            SoundReq(0x43);
            roomSort();
            return;
        }
    }
}

// The object that shows a room
static inline UIObject *RoomInfo_getObject(const groupSelectUIView::RoomInfo *room) {
    return &fileSelUIObjects[room->uiIndex];
}

// Puts the object at a position (20.12 fixed point)
static inline void UIObject_setPos(UIObject *object, s32 x, s32 y) {
    object->pos.x = x;
    object->pos.y = y;
}

// groupSelectUIView::redrawText (0x020b09f4): draws the two text panes of the room again and puts its object at the place of
// the list row index
void groupSelectUIView::redrawText(groupSelectUIView::RoomInfo *room, s32 index) {
    Knife_Message_RedrawText(room->paneNo, NULL);
    Knife_Message_RedrawText(room->paneNo + 1, NULL);
    RoomInfo_getObject(room)->durationFP = 0;
    UIObject_setPos(RoomInfo_getObject(room), 0x80000, (index * 0x28 + 0x30) << 12);
    writeOamBuffer(room, index);
}
