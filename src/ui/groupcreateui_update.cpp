#include "engine/functions.h"
#include "global.h"
#include "knife/comm/wireless_manager.h"
#include "knife/message/groupcreate.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/widget/baseduiview.h"

#define CTRL ((FileSelUIViewCtrl *)data_0217e6f0)

// groupCreateUIView_update (0x020abb58): the per-frame state machine of the group creation view (unk_5f is the
// state, unk_5e the cursor, unk_5c the wait timer of the error dialog)
void groupCreateUIView_update(GroupCreateUIView *self) {
    GroupCreateOamRows rows = data_020de77c;
    void *manager;
    s32 wirelessState;
    s32 i;

    effectState.progress = opTitleState & 0xf;
    manager = func_020909c8();
    wirelessState = ((Knife::Comm::WirelessManager *)manager)->getState();

    switch (self->unk_5f) {
    case 0:
        effectState.timer = 4;
        self->unk_5f = 2;
        groupCreateUIView_move_in(self);
        break;
    case 1:
        effectState.timer = 4;
        self->unk_5f = 2;
        groupCreateUIView_move_in_return(self);
        break;
    case 2:
        *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
        if (UIObject_getDurationRatio(&data_0217f41c) == 0x1000) {
            s8 oldCursor = self->unk_5e;

            switch (data_0212c510) {
            case 0x40:
                self->unk_5e = oldCursor - 1;
                break;
            case 0x80:
                self->unk_5e = oldCursor + 1;
                break;
            case 2:
                if (wirelessState != 0) {
                    if (Knife_Comm_WirelessManager_turnOff(manager)) {
                        groupCreateUIView_move_out_return(self);
                        SoundReq(0x44);
                        self->unk_5f = 3;
                    }
                } else {
                    groupCreateUIView_move_out_return(self);
                    SoundReq(0x44);
                    self->unk_5f = 3;
                }
                break;
            case 1:
                if (oldCursor == 0) {
                    if (subtask_dialogWaitSend(self)) {
                        self->unk_5f = 4;
                    }
                } else {
                    groupCreateUIView_move_out(self);
                    self->unk_5f = 6;
                }
                SoundReq(0x3e);
                break;
            }
            clamp_s8(self->unk_5e, 0, 1);
            if (oldCursor != self->unk_5e) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = data_020de8ac[self->unk_5e].x << 12;
            CTRL->uiObjects[3].pos.y = data_020de8ac[self->unk_5e].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&data_0217f41c) == 0x1000) {
            if (wirelessState == 0) {
                basedUIView_pop_view((basedUIView *)data_0217e6f0);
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
            self->unk_5f = 5;
        }
        break;
    case 5:
        if (UIObject_getDurationRatio(&data_0217f41c) == 0x1000) {
            data_021806f0[0x53e] = 0x84;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&data_0217f41c) == 0x1000) {
            self->entries[self->entryCount++] = 1;
            basedUIView_push_view((basedUIView *)data_0217e6f0, self->secondView);
        }
        break;
    case 7:
        if (self->unk_60 != 0) {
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
            self->unk_60 = 0;
            return;
        }
        if (self->unk_5c > 0x3c) {
            CTRL->uiObjects[0x35].durationFP = 0;
            CTRL->uiObjects[0x35].pos.x = data_020de854[0] << 12;
            CTRL->uiObjects[0x35].pos.y = data_020de854[1] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (data_0212c510 == 1) {
                subtask_dialogDelete();
                self->unk_5f = 0;
                self->unk_5c = 0;
                SoundReq(0x3e);
            }
            return;
        }
        self->unk_5c++;
        return;
    }
    for (i = 0; i < 2; i++) {
        if (self->unk_5e == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.index[i][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.index[i][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}
