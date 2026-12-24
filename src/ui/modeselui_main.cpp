#include <stddef.h>
#include "engine/functions.h"
#include "game/clamp_api.h"
#include "game/fs_api.h"
#include "game/keyread.h"
#include "game/bg_info.h"
#include "knife/message/modeselui_main.h"
#include "ui/modeselui.h"
#include "ui/modeselui_view.h"
#include "ui/view_motion.h"
#include "ui/fileselui.h"
#include "ui/fileselui_view.h"
#include "ui/fileselui_move.h"
#include "knife/subtask/subtask_dialog.h"

#define CTRL ((FileSelUIViewCtrl *)data_0217e6f0)

static inline UIObject *getCtrlObject(FileSelUIViewCtrl *ctrl, s32 index) {
    return &ctrl->uiObjects[index];
}

static inline void setObjectVisible(UIObject *object, u8 visible) {
    object->unk_02[1] = visible;
}

// modeSelUIView::updateMain() (0x020a94b4): the three items of the mode select screen (unk_5d is the state, unk_5b the
// item under the cursor)
s32 modeSelUIView_updateMain(void *arg) {
    ModeSelUIView *self = (ModeSelUIView *)arg;
    ModeSelIndexTable rowsA = data_020de798;
    ModeSelIndexTable rowsB = data_020de7a0;
    ModeSelNeighbors nbr = data_020de7d8;
    s32 result = 0;
    s32 i;
    u32 j;
    s32 next;
    s32 dur;

    switch (self->unk_5d) {
    case 0:
        for (j = 0; j < 3; j++) {
            if (j == *(u8 *)&data_0217e6f0[offsetof(FileSelUIViewCtrl, unk_253d)]) {
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2]), 1);
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2 + 1]), 1);
                setObjectVisible(getCtrlObject(CTRL, (u8)j), 1);
            } else {
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2]), 0);
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2 + 1]), 0);
                setObjectVisible(getCtrlObject(CTRL, (u8)j), 0);
            }
        }
        if (UIObject_getDurationRatio(&data_0217eef4) != 0x1000) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[1]);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[3]);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[5]);
            return 0;
        }
        switch (data_0212c510) {
        case 0x40:
            next = nbr.next[(s8)self->unk_5b * 4];
            if (next != -1) {
                self->unk_5b = next;
                SoundReq(0x3d);
            }
            break;
        case 0x80:
            next = nbr.next[(s8)self->unk_5b * 4 + 1];
            if (next != -1) {
                self->unk_5b = next;
                SoundReq(0x3d);
            }
            break;
        case 0x20:
            next = nbr.next[(s8)self->unk_5b * 4 + 2];
            if (next != -1) {
                self->unk_5b = next;
                SoundReq(0x3d);
            }
            break;
        case 0x10:
            next = nbr.next[(s8)self->unk_5b * 4 + 3];
            if (next != -1) {
                self->unk_5b = next;
                SoundReq(0x3d);
            }
            break;
        case 2:
            SoundReq(0x44);
            result = 3;
            break;
        case 1:
            SoundReq(0x3e);
            if ((s8)self->unk_5b == 0) {
                func_020a94a4(self);
                dur = data_020de844;
                UIObject_movePos(&data_0217ec8c, data_020de864[0] << 12, (data_020de864[1] + data_020de834) << 12, dur, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, (sListPanelPos[1] + data_020de840) << 12, dur, ANIMATION_CURVE_EASE_IN);
                CARD_LockBackup(self->base.parent);
                {
                    FileSelUIView *parent = (FileSelUIView *)self->base.parent;
                    u32 *list = &parent->value48;
                    u32 pos = list[0];
                    u32 *slot = list + 1 + pos;
                    list[0] = pos + 1;
                    *slot = 1;
                }
                self->unk_5d = 0x19;
            } else if ((s8)self->unk_5b == 1) {
                switch (fsFileCount()) {
                case 0:
                    subtask_dialogCreate(0, 0, 0, 0);
                    self->unk_5d = 5;
                    break;
                case 3:
                    subtask_dialogCreate(1, 0, 0, 0);
                    self->unk_5d = 5;
                    break;
                default:
                    func_020a94a4(self);
                    dur = data_020de844;
                    UIObject_movePos(&data_0217ec8c, data_020de864[0] << 12, (data_020de864[1] + data_020de834) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, (sListPanelPos[1] + data_020de840) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    self->unk_5d = 0x14;
                    break;
                }
            } else if ((s8)self->unk_5b == 2) {
                if (fsFileCount() != 0) {
                    func_020a94a4(self);
                    dur = data_020de844;
                    UIObject_movePos(&data_0217ec8c, data_020de864[0] << 12, (data_020de864[1] + data_020de834) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&data_0217f314, sListPanelPos[0] << 12, (sListPanelPos[1] + data_020de840) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    self->unk_5d = 0xa;
                } else {
                    subtask_dialogCreate(2, 0, 0, 0);
                }
            }
            break;
        }
        clamp_s8(self->unk_5b, 0, 2);
        CTRL->uiObjects[3].durationFP = 0;
        CTRL->uiObjects[3].pos.x = data_020de8e4[(s8)self->unk_5b].x << 12;
        CTRL->uiObjects[3].pos.y = data_020de8e4[(s8)self->unk_5b].y << 12;
        fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        break;
    case 5:
        CTRL->uiObjects[23].unk_02[1] = 0;
        if (data_0212c510 == 1) {
            CTRL->uiObjects[23].unk_02[1] = 1;
            subtask_dialogDelete();
            self->unk_5d = 0;
        }
        break;
    case 10:
        if (UIObject_getDurationRatio(&data_0217eef4) == 0x1000) {
            result = 5;
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(&data_0217eef4) == 0x1000) {
            result = 4;
        }
        break;
    case 0x19:
        if (fileSelUIView_moveOut_wait(self->base.parent)) {
            basedUIView_push_view((basedUIView *)CTRL, self->child);
        }
        break;
    }
    for (i = 0; i < 3; i++) {
        if ((s8)self->unk_5b == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[i * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[i * 2 + 1]);
        }
    }
    return result;
}
