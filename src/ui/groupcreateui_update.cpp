#include "engine/functions.h"
#include "global.h"
#include "knife/comm/wireless_manager.h"
#include "knife/message/groupcreate.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/widget/baseduiview.h"
#include "ui/fileselui.h"

#define CTRL (&fileSelCtrl)

// groupCreateUIView_update (0x020abb58): the per-frame state machine of the group creation view
// (timer is the wait timer of the error dialog)
void groupCreateUIView_update(GroupCreateUIView *self) {
    GroupCreateOamRows rows = groupCreate_oamRowTable;
    void *manager;
    s32 wirelessState;
    s32 i;

    effectState.progress = opTitleState & 0xf;
    manager = Knife_Comm_WirelessManager_getInstance();
    wirelessState = ((Knife::Comm::WirelessManager *)manager)->getState();

    switch (self->state) {
    case 0:
        effectState.timer = 4;
        self->state = 2;
        groupCreateUIView_move_in(self);
        break;
    case 1:
        effectState.timer = 4;
        self->state = 2;
        groupCreateUIView_move_in_return(self);
        break;
    case 2:
        *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
        if (UIObject_getDurationRatio(&groupCreate_row0Object0) == 0x1000) {
            s8 oldCursor = self->cursor;

            switch (keysPressed) {
            case 0x40:
                self->cursor = oldCursor - 1;
                break;
            case 0x80:
                self->cursor = oldCursor + 1;
                break;
            case 2:
                if (wirelessState != 0) {
                    if (Knife_Comm_WirelessManager_turnOff(manager)) {
                        groupCreateUIView_move_out_return(self);
                        SoundReq(0x44);
                        self->state = 3;
                    }
                } else {
                    groupCreateUIView_move_out_return(self);
                    SoundReq(0x44);
                    self->state = 3;
                }
                break;
            case 1:
                if (oldCursor == 0) {
                    if (subtask_dialogWaitSend(self)) {
                        self->state = 4;
                    }
                } else {
                    groupCreateUIView_move_out(self);
                    self->state = 6;
                }
                SoundReq(0x3e);
                break;
            }
            clamp_s8(self->cursor, 0, 1);
            if (oldCursor != self->cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = groupCreate_cursorPosTable[self->cursor].x << 12;
            CTRL->uiObjects[3].pos.y = groupCreate_cursorPosTable[self->cursor].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&groupCreate_row0Object0) == 0x1000) {
            if (wirelessState == 0) {
                basedUIView_pop_view(&fileSelCtrl.base);
            } else if (wirelessState != 3) {
                Knife_Comm_WirelessManager_turnOff(manager);
            }
        }
        break;
    case 4:
        if (wirelessState == 8) {
            MachiukeStart();
            effectState.frames = 0;
            groupCreateUIView_move_out(self);
            self->state = 5;
        }
        break;
    case 5:
        if (UIObject_getDurationRatio(&groupCreate_row0Object0) == 0x1000) {
            fileSelCtrl.pendingFlag = 0x84;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&groupCreate_row0Object0) == 0x1000) {
            self->entries[self->entryCount++] = 1;
            basedUIView_push_view(&fileSelCtrl.base, self->secondView);
        }
        break;
    case 7:
        if (self->hasConnectError != 0) {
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
            self->hasConnectError = 0;
            return;
        }
        if (self->timer > 0x3c) {
            CTRL->uiObjects[0x35].durationFP = 0;
            CTRL->uiObjects[0x35].pos.x = uiWaitDialog_position[0] << 12;
            CTRL->uiObjects[0x35].pos.y = uiWaitDialog_position[1] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed == 1) {
                subtask_dialogDelete();
                self->state = 0;
                self->timer = 0;
                SoundReq(0x3e);
            }
            return;
        }
        self->timer++;
        return;
    }
    for (i = 0; i < 2; i++) {
        if (self->cursor == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.index[i][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.index[i][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}
