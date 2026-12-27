#include "engine/functions.h"
#include "global.h"
#include "game/keyread.h"
#include "knife/message/groupcreate.h"
#include "knife/message/message_classes.h"
#include "ui/groupselect_scan_api.h"
#include "ui/os_blocking_mode_api.h"
#include "ui/groupselectuiview.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/comm_parentinfo.h"
#include "ui/fileselui.h"

#define CTRL (&fileSelCtrl)

// Whole-pixel accessors of a UIObject position (the position is kept in 20.12 fixed point); inlined by mwcc, which
// keeps the shift pair instead of folding it into a mask
static inline s32 uiObjectPixelX(const UIObject *o) { return o->pos.x >> 12; }
static inline s32 uiObjectPixelY(const UIObject *o) { return o->pos.y >> 12; }
static inline void uiObjectSetPixelX(UIObject *o, s32 x) { o->pos.x = x << 12; }
static inline void uiObjectSetPixelY(UIObject *o, s32 y) { o->pos.y = y << 12; }
// Adds the OAM cells of one text pane of the room list
static inline void addTextPaneOam(FileSelUIViewCtrl *ctrl, s32 pane) {
    u8 *cellBase;
    u32 cellIndex;
    Knife::Message::RenderTarget *target = (Knife::Message::RenderTarget *)Knife_Message_GetRenderTarget(pane);
    cellIndex = target->firstOamIndex;
    cellBase = (u8 *)target->oamBase;
    s32 objCount = target->getNumberOfUsingOBJ();
    fileSelUIViewCtrl_addOamEntry_0ad9a4(ctrl, cellBase + (cellIndex << 3), objCount);
}
// groupSelectUIView::update() (0x020b0014): state machine of the room list (see groupSelectUIView::state): slide in,
// scan and list the rooms, join the chosen room, slide out; at the end the room panes and the title dialog are redrawn
void groupSelectUIView::update(void) {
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
        if (UIObject_getDurationRatio((UIObject *)groupSelListPanel) == 0x1000) {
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
            if (OS_GetPrintBlockingMode(this) != 0) {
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
                CTRL->uiObjects[3].durationFP = 0;
                CTRL->uiObjects[3].pos.x = groupSelCursorPos[selectedRoom].x << 12;
                CTRL->uiObjects[3].pos.y = groupSelCursorPos[selectedRoom].y << 12;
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
            basedUIView_pop_view(&fileSelCtrl.base);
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
            CTRL->uiObjects[0x35].durationFP = 0;
            CTRL->uiObjects[0x35].pos.x = posX;
            CTRL->uiObjects[0x35].pos.y = posY;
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
            obj = &fileSelUIObjects[rooms[j]->uiIndex];
            next = &fileSelUIObjects[(u8)(rooms[j]->uiIndex + 1)];
            posX = uiObjectPixelX(obj);
            posY = uiObjectPixelY(obj);
            next->durationFP = 0;
            uiObjectSetPixelX(&fileSelUIObjects[(u8)(rooms[j]->uiIndex + 1)], posX);
            uiObjectSetPixelY(&fileSelUIObjects[(u8)(rooms[j]->uiIndex + 1)], posY);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, (u8)(rooms[j]->uiIndex + 1));
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x22);
}
