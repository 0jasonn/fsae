// groupSelectUIView: the view in which a player picks a group to join (room list, moves, wireless scan, room texts
// and drawing).

#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/groupselectuiview.h"
#include "ui/widget/uiobject.h"
#include "ui/fileselui.h"
#include "ui/view_motion.h"
#include "game/keyread.h"
#include "knife/message/groupcreate.h"
#include "knife/message/message_classes.h"
#include "ui/groupselect_scan_api.h"
#include "ui/os_blocking_mode_api.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/comm_parentinfo.h"
#include "knife/subtask/subtask.h"
#include "knife/comm/wirelessmanager.h"
#include "knife/message/text_tokenizer.h"
#include "knife/app/knife_app.h"
#include "knife/message/setuprt.h"
#include "game/bg_info.h"
#include "engine/screen_globals.h"

extern "C" u32 Knife_Message_getCESObject_021770b4(const void *a);

// groupSelectUIView::vfunc0 (initialize, 0x020afc70): view id 4, no rooms, no dialog and the first state
void groupSelectUIView::vfunc0(void) {
    viewId = 4;
    waitFrames = 0;
    selectedRoom = 0;
    state = 0;
    scanFlag = 0;
    MI_CpuFill(slots, 0, 0x80);
    roomCount = 0;
    dialogId = -1;
}

#define CTRL (&fileSelCtrl)

// Slides the top panel and the list panel from their hidden positions into place.
void groupSelectUIView::move_in(void) {
    CTRL->uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL].durationFP = 0;
    CTRL->uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL].pos.x = sTopPanelPos[0] << 12;
    CTRL->uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL].pos.y = (sTopPanelPos[1] + sTopPanelHiddenY) << 12;
    CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].durationFP = 0;
    CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].pos.x = sListPanelPos[0] << 12;
    CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL], sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames,
                     ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames,
                     ANIMATION_CURVE_EASE_OUT);
}

// Slides both panels out and the rooms off to the left.
void groupSelectUIView::move_out(void) {
    s32 duration = sPanelLeaveFrames;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    moveOutRoom();
    moveFrames = sViewLeaveFrames;
}

// Slides both panels out and the rooms off to the right.
void groupSelectUIView::move_return(void) {
    s32 duration = sPanelLeaveFrames;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration,
                     ANIMATION_CURVE_EASE_IN);
    moveReturnRoom();
    moveFrames = sViewLeaveFrames;
}

// groupSelectUIView::moveOutRoom (0x020afef4): every room slides to x = -128 and is redrawn at its new position
void groupSelectUIView::moveOutRoom(void) {
    u32 i;
    UIObject *obj;

    for (i = 0; i < roomCount; i++) {
        obj = fileSelCtrl.getObject(rooms[i]->uiIndex);
        UIObject_movePos(obj, -0x80000, obj->pos.y & -0x1000, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        writeOamBuffer(rooms[i], i);
    }
}

// groupSelectUIView::moveReturnRoom (0x020aff84): every room slides to x = 384 and is redrawn at its new position
void groupSelectUIView::moveReturnRoom(void) {
    u32 i;
    UIObject *obj;

    for (i = 0; i < roomCount; i++) {
        obj = fileSelCtrl.getObject(rooms[i]->uiIndex);
        UIObject_movePos(obj, 0x180000, obj->pos.y & -0x1000, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        writeOamBuffer(rooms[i], i);
    }
}

// Whole-pixel accessors of a UIObject position (the position is kept in 20.12 fixed point); inlined by mwcc, which
// keeps the shift pair instead of folding it into a mask
static inline s32 uiObjectPixelX(const UIObject *o) { return o->pos.x >> 12; }
static inline s32 uiObjectPixelY(const UIObject *o) { return o->pos.y >> 12; }
static inline void uiObjectSetPixelX(UIObject *o, s32 x) { o->pos.x = x << 12; }
static inline void uiObjectSetPixelY(UIObject *o, s32 y) { o->pos.y = y << 12; }
// Adds the OAM cells of one text pane of the room list
static inline void addTextPaneOam(fileSelUIViewCtrl *ctrl, s32 pane) {
    u8 *cellBase;
    u32 cellIndex;
    Knife::Message::RenderTarget *target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(pane);
    cellIndex = target->firstOamIndex;
    cellBase = (u8 *)target->oamBase;
    s32 objCount = target->getNumberOfUsingOBJ();
    fileSelUIViewCtrl_addOamEntry_0ad9a4(ctrl, cellBase + (cellIndex << 3), objCount);
}
// groupSelectUIView::vfunc1 (update, 0x020b0014): state machine of the room list (see groupSelectUIView::state): slide
// in, scan and list the rooms, join the chosen room, slide out; at the end the room panes and the title dialog are
// redrawn
void groupSelectUIView::vfunc1(void) {
    void *manager = Knife_Comm_WirelessManager_getInstance();
    s32 wirelessState = ((Knife::Comm::WirelessManager *)manager)->getState();
    const u8 *scanResult;
    s32 oldSelection;
    s32 scanIndex;
    u32 i;
    u32 previousDialog;
    UIObject *obj;
    UIObject *next;
    BOOL same;
    s32 posX;
    s32 posY;

    switch (state) {
    case 0:
        move_in();
        selectedRoom = 0;
        state = 1;
        break;
    case 1:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_TOP_PANEL]) == 0x1000) {
            if (groupSelect_startScanWait(this) != 0) {
                state = 2;
            } else if (keysPressed == 2 && wirelessState == 2) {
                SoundReq(0x44);
                move_return();
                state = 7;
            }
        }
        break;
    case 2:
        if (wirelessState == 5) {
            updateScan();
            if (keysPressed == 2) {
                if (stopScan() != 0) {
                    SoundReq(0x44);
                    move_return();
                    state = 7;
                    break;
                }
            }
            if (groupSelectUIView_hasRooms(this) != 0) {
                oldSelection = selectedRoom;
                if (keysPressed == 0x40) {
                    selectedRoom = oldSelection - 1;
                } else if (keysPressed == 0x80) {
                    selectedRoom = oldSelection + 1;
                } else if (keysPressed == 1) {
                    state = 3;
                }
                clamp_s8((signed char &)selectedRoom, 0, (s8)(getNumOfRoom() - 1));
                if (oldSelection != selectedRoom) {
                    SoundReq(0x3d);
                }
                CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
                CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = groupSelCursorPos[selectedRoom].x << 12;
                CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = groupSelCursorPos[selectedRoom].y << 12;
                fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
            }
        } else if (wirelessState != 4) {
            state = 1;
        }
        break;
    case 3:
        if (wirelessStartAsChild() != 0) {
            state = 4;
        } else {
            state = 1;
        }
        break;
    case 4:
        if (wirelessState == 2) {
            RoomInfo roomCopy = *rooms[selectedRoom];
            scanResult = NULL;
            for (scanIndex = 0; scanIndex < Knife_Comm_WirelessManager_getMaxParents(manager); scanIndex++) {
                scanResult = (const u8 *)((Knife::Comm::WirelessManager *)manager)->getScanResult(scanIndex);
                if (scanResult != NULL) {
                    same = scanResult[8] == roomCopy.id[0] && scanResult[9] == roomCopy.id[1] &&
                        scanResult[10] == roomCopy.id[2] && scanResult[11] == roomCopy.id[3] &&
                        scanResult[12] == roomCopy.id[4] && scanResult[13] == roomCopy.id[5];
                    if (same && scanResult == connectTarget) {
                        break;
                    }
                }
            }
            if (scanResult == connectTarget && ((Knife::Comm::WirelessManager *)manager)->connect((const Knife::Comm::ParentInfo *)connectTarget, 0x34, NULL) != 0) {
                state = 5;
                SoundReq(0x3e);
            } else {
                state = 1;
                SoundReq(0x40);
            }
        }
        break;
    case 5:
        if (wirelessState == 0xb) {
            move_out();
            state = 6;
        } else if (wirelessState == 2) {
            switch (Knife_Comm_WirelessManager_getConnectResult(manager)) {
            case 2:
                state = 9;
                waitFrames = 0;
                subtask_dialogCreate(0xc, 0, 0, 0);
                break;
            case 3:
                state = 9;
                waitFrames = 0;
                subtask_dialogCreate(0xe, 0, 0, 0);
                break;
            default:
                state = 1;
                break;
            }
        }
        break;
    case 6:
        moveFrames--;
        if (moveFrames == 0) {
            clearRoom();
            MachiukeStart();
            fileSelCtrl.pendingFlag = 0x84;
        } else {
            for (i = 0; i < roomCount; i++) {
                writeOamBuffer(rooms[i], i);
            }
        }
        break;
    case 7:
        moveFrames--;
        if (moveFrames == 0) {
            clearRoom();
            basedUIView_pop_view(&fileSelCtrl);
            return;
        }
        for (i = 0; i < roomCount; i++) {
            writeOamBuffer(rooms[i], i);
        }
        break;
    case 8:
        if (scanFlag != 0) {
            switch (Knife_Comm_WirelessManager_getConnectResult(manager)) {
            case 2:
                subtask_dialogCreate(0xc, 0, 0, 0);
                break;
            case 3:
                subtask_dialogCreate(0xe, 0, 0, 0);
                break;
            default:
                subtask_dialogCreate(0xd, 0, 0, 0);
                break;
            }
            scanFlag = 0;
            return;
        }
        if (waitFrames > 0x3c) {
            posX = uiWaitDialog_position[0] << 12;
            posY = uiWaitDialog_position[1] << 12;
            CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].pos.x = posX;
            CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].pos.y = posY;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed == 1) {
                subtask_dialogDelete();
                state = 0;
                waitFrames = 0;
                SoundReq(0x3e);
                clearRoom();
            }
            return;
        }
        waitFrames++;
        return;
    case 9:
        if (waitFrames > 0x3c) {
            if (keysPressed == 1) {
                subtask_dialogDelete();
                state = 0;
                waitFrames = 0;
                SoundReq(0x3e);
                clearRoom();
            }
        } else {
            waitFrames++;
        }
        break;
    }
    previousDialog = (u16)dialogId;
    if (getNumOfRoom() == 0 && state != 4 && state != 5 && state != 6) {
        dialogId = 0x83d;
    } else {
        dialogId = 0x83e;
    }
    if (previousDialog != dialogId) {
        knife_title_dialogDisp(dialogId);
    }
    for (u32 j = 0; j < getNumOfRoom(); j++) {
        addTextPaneOam(CTRL, rooms[j]->paneNo);
        addTextPaneOam(CTRL, rooms[j]->paneNo + 1);
        if (selectedRoom == j) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rooms[j]->uiIndex);
        } else {
            obj = fileSelCtrl.getObject(rooms[j]->uiIndex);
            next = fileSelCtrl.getObject((u8)(rooms[j]->uiIndex + 1));
            posX = uiObjectPixelX(obj);
            posY = uiObjectPixelY(obj);
            next->durationFP = 0;
            uiObjectSetPixelX(fileSelCtrl.getObject((u8)(rooms[j]->uiIndex + 1)), posX);
            uiObjectSetPixelY(fileSelCtrl.getObject((u8)(rooms[j]->uiIndex + 1)), posY);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, (u8)(rooms[j]->uiIndex + 1));
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x22);
}

// groupSelectUIView_hasRooms(self) (0x020b07a4): non-zero when groupSelectUIView::getNumOfRoom of self is non-zero
s32 groupSelectUIView_hasRooms(void *self) {
    return ((groupSelectUIView *)self)->getNumOfRoom() != 0;
}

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

// groupSelectUIView::addRoomPane (0x020b0800): updates the room with the same id, or takes the first free slot for a
// new room (copies its name, draws it and appends it to the list), then sorts the list
void groupSelectUIView::addRoomPane(const u8 *id, const u16 *name, u32 nameBytes, u8 nameIndex, u32 sortKey) {
    u32 uiIndex[8] = {0x23, 0x27, 0x29, 0x2b, 0x2d, 0x2f, 0x31, 0x33}; // the first four are used
    RoomInfo *room;
    RoomInfo *slot;
    u32 i;
    u32 index;
    BOOL same;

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
            slot->uiIndex = uiIndex[i];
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
    return fileSelCtrl.getObject(room->uiIndex);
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

// Places of the two texts of a room relative to its object
static UIPos2 groupSelRoomCountPos = {40, -8};
static UIPos2 groupSelRoomNamePos = {-72, -8};

// OAM buffer of the texts (the sub screen)
static GXOamAttr groupSelTextOam[64];

// The texts of the room list: name and number of players of each of the four rooms
static Knife::Message::RenderTargetDesc groupSelTextTargets[8] = {
    {0x2328, 14, NULL, 0, 56, 40, 12, 2, 6, 2, 2, 1, 0, 0},
    {0x2329, 14, NULL, 16, 168, 40, 10, 2, 6, 2, 2, 1, 12, 0},
    {0x232a, 14, NULL, 64, 56, 80, 12, 2, 6, 2, 2, 1, 3, 0},
    {0x232b, 14, NULL, 80, 168, 80, 10, 2, 6, 2, 2, 1, 15, 0},
    {0x232c, 14, NULL, 128, 56, 120, 12, 2, 6, 2, 2, 1, 6, 0},
    {0x232d, 14, NULL, 144, 168, 120, 10, 2, 6, 2, 2, 1, 18, 0},
    {0x232e, 14, NULL, 192, 56, 160, 12, 2, 6, 2, 2, 1, 9, 0},
    {0x232f, 14, NULL, 208, 168, 160, 10, 2, 6, 2, 2, 1, 21, 0},
};

// groupSelectUIView::writeOamBuffer (0x020b0a6c): writes the OAM cells of the two panes of a room at its position
void groupSelectUIView::writeOamBuffer(RoomInfo *room, s32 index) {
    Knife::Message::RenderTarget *target;
    UIObject *obj;

    target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(room->paneNo);
    obj = fileSelCtrl.getObject(room->uiIndex);
    NNS_G2dArrangeOBJ2DRect(target->oamBase + target->firstOamIndex, target->widthCells, target->heightCells,
                  groupSelRoomNamePos.x + (obj->pos.x >> 12), groupSelRoomNamePos.y + (obj->pos.y >> 12), 0, target->charOffset);
    target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(room->paneNo + 1);
    obj = fileSelCtrl.getObject(room->uiIndex);
    NNS_G2dArrangeOBJ2DRect(target->oamBase + target->firstOamIndex, target->widthCells, target->heightCells,
                  groupSelRoomCountPos.x + (obj->pos.x >> 12), groupSelRoomCountPos.y + (obj->pos.y >> 12), 0, target->charOffset);
}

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
        fileSelCtrl.getObject(moved->uiIndex)->durationFP = 0;
        fileSelCtrl.getObject(moved->uiIndex)->pos.x = 0x80000;
        fileSelCtrl.getObject(moved->uiIndex)->pos.y = (i * 0x28 + 0x30) << 12;
        writeOamBuffer(moved, i);
    }
    roomCount--;
}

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
        fileSelCtrl.getObject(room->uiIndex)->durationFP = 0;
        fileSelCtrl.getObject(room->uiIndex)->pos.x = 0x80000;
        fileSelCtrl.getObject(room->uiIndex)->pos.y = (row * 0x28 + 0x30) << 12;
        writeOamBuffer(room, row);
    }
}

// groupSelectUIView::clearRoom (0x020b0d58): forgets all rooms
void groupSelectUIView::clearRoom(void) {
    u32 i;

    roomCount = 0;
    for (i = 0; i < 4; i++) {
        slots[i].active = 0;
    }
}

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

// groupSelect_startScanWait() (0x020b0f8c): switches the wireless manager on, waits until it is ready, then starts
// the scan of the group select screen
BOOL groupSelect_startScanWait(void *self) {
    void *manager;
    s32 state;

    manager = Knife_Comm_WirelessManager_getInstance();
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    if (state == 0) {
        Knife_Comm_WirelessManager_turnOn(manager, 0);
        if (state != 2) {
            do {
                OS_WaitVBlankIntr();
                Knife_Comm_WirelessManager_update(manager);
            } while (((Knife::Comm::WirelessManager *)(manager))->getState() != 2);
        }
    }
    return Knife_Comm_WirelessManager_startScan(manager, 1, NULL);
}

// groupSelectUIView::stopScan (0x020b0fe8): stops the wireless scan; returns the result of the end scan request
BOOL groupSelectUIView::stopScan(void) {
    void *manager;

    manager = Knife_Comm_WirelessManager_getInstance();
    return Knife_Comm_WirelessManager_requestEndScan(manager);
}

// groupSelectUIView::getText (0x020b0ff8): fills the text handle of a room (or of the not-found message)
bool groupSelectUIView::getText(Knife::Message::Text *text, u32 textId, Knife::Message::Language language) {
    // the numbers of players of a room (full width: 1/4 to 4/4)
    static const wchar_t *playerCounts[4] = {L"\xff11\xff0f\xff14", L"\xff12\xff0f\xff14", L"\xff13\xff0f\xff14",
                                            L"\xff14\xff0f\xff14"};
    RoomInfo *room;
    const void *arg;
    const u16 *str;
    s32 index;

    room = getRoomInfoFromTextID(textId);
    if (room == NULL) {
        arg = playerCounts[0];
        text->data = (const u16 *)arg;
        text->size = 6;
    } else if ((textId - 0x2328) & 1) {
        index = (s32)room->nameIndex - 1;
        if (index < 0) {
            index = 0;
        }
        if (index > 3) {
            index = 3;
        }
        str = (const u16 *)playerCounts[index];
        arg = (const void *)6;
        text->size = 6;
        text->data = str;
    } else {
        arg = (const void *)0xc;
        text->data = room->name;
        text->size = 0xc;
    }
    text->ces = (Knife::Message::ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4(arg);
    return true;
}

// groupSelectUIView::getRoomInfoFromTextID (0x020b108c): the room slot that owns a text pane, NULL if none does
groupSelectUIView::RoomInfo *groupSelectUIView::getRoomInfoFromTextID(u32 textId) {
    u32 i;
    u32 pane;

    pane = textId - 0x2328;
    for (i = 0; i < 4; i++) {
        if (pane == slots[i].paneNo || pane == slots[i].paneNo + 1) {
            return &slots[i];
        }
    }
    return NULL;
}

// groupSelectUIView::vfunc2 (finalize, 0x020b10d0): empty
void groupSelectUIView::vfunc2(void) {
}

// The text render scene of the group select screen
static Knife::Message::TextRenderSceneInfo groupSelTextSceneInfo = {
    0x400,
    {1, 1, 1, 1, 1, 1, 1, 1}, // BG palettes, main screen
    {1, 1, 1, 1, 1, 1, 1, 1}, // OBJ palettes, main screen
    {1, 1, 1, 1, 1, 1, 1, 1}, // BG palettes, sub screen
    {15, 1, 1, 1, 1, 1, 1, 1}, // OBJ palettes, sub screen
    {NULL}, {NULL},    // BG and OBJ screen buffers
    NULL, NULL,        // OAM buffers
    {{{0}}}, 0, 0,     // pictograms, main screen
    {{{0}}}, 0, 0,     // pictograms, sub screen
    {0}, 0, 0,         // renderer arguments, character and line spacing
    8, groupSelTextTargets,
};

// groupSelectUIView::enter (viewWillApper, 0x020b10d4): sets the text renderer up with the view as text getter, clears
// the room slots, picks the start state from the lobby scan flag and sets the sub screen layers
void groupSelectUIView::enter(void) {
    groupSelTextSceneInfo.oamSub = groupSelTextOam;
    Knife::Message::SetupTextRenderer(&groupSelTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      this);

    MI_CpuFill(slots, 0, sizeof(slots));
    u8 *pending = &menuReturnFlag;
    if (*pending == 2 && screenFlags.lobbyError == -1)
        scanFlag = 1;
    *pending = 0;

    waitFrames = 0;
    selectedRoom = 0;
    roomCount = 0;
    dialogId = -1;
    if (scanFlag != 0)
        state = 8;
    else
        state = 0;

    *(volatile u32 *)0x04001000 = (*(volatile u32 *)0x04001000 & ~0x1f00) | 0x1900;
}

// groupSelectUIView::leave (viewDidDisapper, 0x020b11a0): leaves the text renderer and the title dialog, and clears
// the text buffer of the view
void groupSelectUIView::leave(void) {
    Knife_Message_CleanupTextRenderer();
    knife_title_dialogDelete();
    subTaskSendObjChar(fileSelCtrl.objInfo.charChunk->pRawData, 0, 0x2000);
}
