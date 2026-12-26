#include "engine/functions.h"
#include "global.h"
#include "ui/widget/uiobject.h"
#include "ui/groupselectuiview.h"

// groupSelectUIView::roomSort (0x020b0c38): bubble-sorts the room list so that the rooms with the largest sort key
// come first; when the order changed, every room is moved back to its row (x 0x80, y 0x30 + 0x28 per row) and redrawn
void groupSelectUIView::roomSort(void) {
    BOOL changed;
    u32 i;
    u32 j;
    u32 row;
    RoomInfo *upper;
    RoomInfo *lower;
    RoomInfo *room;

    changed = 0;
    if (getNumOfRoom() < 2) {
        return;
    }
    for (i = 0; i < getNumOfRoom(); i++) {
        for (j = getNumOfRoom() - 1; j > i; j--) {
            upper = rooms[j - 1];
            lower = rooms[j];
            if (lower->sortKey > upper->sortKey) {
                rooms[j] = upper;
                changed = 1;
                rooms[j - 1] = lower;
            }
        }
    }
    if (!changed) {
        return;
    }
    for (row = 0; row < getNumOfRoom(); row++) {
        room = rooms[row];
        fileSelUIObjects[room->uiIndex].durationFP = 0;
        fileSelUIObjects[room->uiIndex].pos.x = 0x80000;
        fileSelUIObjects[room->uiIndex].pos.y = (row * 0x28 + 0x30) << 12;
        writeOamBuffer(room, row);
    }
}
