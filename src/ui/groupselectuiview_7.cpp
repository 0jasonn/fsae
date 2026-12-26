#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "ui/widget/uiobject.h"
#include "ui/groupselectuiview.h"

// Functions in this file (original names from the debug build):
//   groupSelectUIView::writeOamBuffer (0x020b0a6c)

// groupSelectUIView::writeOamBuffer (0x020b0a6c): writes the OAM cells of the two panes of a room at its position
void groupSelectUIView::writeOamBuffer(RoomInfo *room, s32 index) {
    Knife::Message::RenderTarget *target;
    UIObject *obj;

    target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(room->paneNo);
    obj = &fileSelUIObjects[room->uiIndex];
    NNS_G2dArrangeOBJ2DRect(target->oamBase + target->firstOamIndex, target->widthCells, target->heightCells,
                  ((s32 *)groupSelRoomTextLayout)[0] + (obj->pos.x >> 12), ((s32 *)groupSelRoomTextLayout)[1] + (obj->pos.y >> 12), 0, target->charOffset);
    target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(room->paneNo + 1);
    obj = &fileSelUIObjects[room->uiIndex];
    NNS_G2dArrangeOBJ2DRect(target->oamBase + target->firstOamIndex, target->widthCells, target->heightCells,
                  ((s32 *)groupSelRoomTextLayout)[2] + (obj->pos.x >> 12), ((s32 *)groupSelRoomTextLayout)[3] + (obj->pos.y >> 12), 0, target->charOffset);
}

// Functions in this file (original names from the debug build):
//   groupSelectUIView::removeRoomPane (0x020b0b40)

// groupSelectUIView::removeRoomPane (0x020b0b40): removes a room from the list and moves the rooms behind it up one row
void groupSelectUIView::removeRoomPane(RoomInfo *room) {
    u32 i;
    u32 found;
    RoomInfo *moved;

    found = 0xffffffff;
    for (i = 0; i < roomCount; i++) {
        if (rooms[i] == room) {
            found = i;
            room->active = 0;
            room->isSeen = 0;
            SoundReq(0x44);
            break;
        }
    }
    if (found == 0xffffffff) {
        return;
    }
    for (i = found; i < roomCount - 1; i++) {
        moved = rooms[i + 1];
        rooms[i] = moved;
        fileSelUIObjects[moved->uiIndex].durationFP = 0;
        fileSelUIObjects[moved->uiIndex].pos.x = 0x80000;
        fileSelUIObjects[moved->uiIndex].pos.y = (i * 0x28 + 0x30) << 12;
        writeOamBuffer(moved, i);
    }
    roomCount--;
}
