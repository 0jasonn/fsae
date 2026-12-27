// groupCreateUIView: the view of the player who creates a wireless group.

#include "engine/functions.h"
#include "ui/groupcreateui.h"
#include "ui/view_construction.h"
#include "ui/groupselectuiview.h"
#include "ui/session_flags.h"
#include "ui/fileselui.h"
#include "engine/screen_globals.h"
#include "global.h"
#include "knife/message/groupcreateui_move.h"
#include "knife/comm/wireless_manager.h"
#include "knife/message/groupcreate.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/widget/baseduiview.h"

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

// Placement form of operator new: returns the given address, to construct a view in static storage.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// groupCreateUIView_initialize (0x020ab524): constructs the two static child views once, initialises the base view and
// sets the root view
void groupCreateUIView_initialize(GroupCreateUIView *self) {
    if ((uiViewGuards.groupCreateChild & 1) == 0) {
        ::new (&groupCreateGroupSelView) groupSelectUIView;
        uiViewGuards.groupCreateChild |= 1;
    }
    if ((uiViewGuards.groupCreateRoot & 1) == 0) {
        ::new (&uiViewGuards.groupCreateBase) basedUIView;
        uiViewGuards.groupCreateRoot |= 1;
    }
    basedUIView_initialize(&self->base);
    self->rootView = &uiViewGuards.groupCreateBase;
    self->secondView = (basedUIView *)(UIView *)&groupCreateGroupSelView;
    self->rootView->vfunc0();
    self->secondView->vfunc0();
    self->base.viewId = 3;
    basedUIView_setRootView(&self->base, self->rootView);
    self->cursor = 0;
    self->hasConnectError = 0;
    self->timer = 0;
    self->state = 0;
    self->entryCount = 0;
}

#pragma use_simple_stdpnew reset

// Appearing: after a return from the game it pushes the second view again (next screen 4) or notes a connection error.
// Then it restores the saved entry, picks the first state (7 error, 1 returning, 0 new) and shows the title message.
void groupCreateUIView_viewWillApper(GroupCreateUIView *self) {
    s32 entry = 0;
    u8 *pending = &menuReturnFlag;
    if (*pending) {
        if ((s8)screenFlags.lobbyNextScreen == 4) {
            basedUIView_push_view(&fileSelCtrl.base, self->secondView);
            return;
        }
        s8 *state = &menuReturnError;
        if (*state == -1) {
            self->hasConnectError = 1;
            *state = 0;
        }
        *pending = 0;
        entry = 1;
    }
    s32 empty = self->entryCount == 0;
    if (!empty) {
        self->entryCount--;
        entry = self->entries[self->entryCount];
    }
    self->timer = 0;
    if (self->hasConnectError) self->state = 7;
    else if (entry) self->state = 1;
    else self->state = 0;
    knife_title_dialogDisp(0x83c);
}

// groupCreateUIView leave (0x020ab6cc): empty
void groupCreateUIView_leave(void *self) {
}

// groupCreateUIView::move(0): places the list objects right of the screen and slides them in (0x020ab6d0)
void groupCreateUIView_move_in(GroupCreateUIView *self) {
    fileSelCtrl.uiObjects[26].durationFP = 0;
    fileSelCtrl.uiObjects[26].pos.x = (groupCreate_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[26].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[27].durationFP = 0;
    fileSelCtrl.uiObjects[27].pos.x = (groupCreate_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[27].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[28].durationFP = 0;
    fileSelCtrl.uiObjects[28].pos.x = (groupCreate_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[28].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[29].durationFP = 0;
    fileSelCtrl.uiObjects[29].pos.x = (groupCreate_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[29].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[23].durationFP = 0;
    fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&groupCreate_row0Object0, groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row0Object1, groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row1Object0, groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row1Object1, groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// groupCreateUIView::move(2): places the list objects left of the screen and slides them in (0x020ab81c)
void groupCreateUIView_move_in_return(GroupCreateUIView *self) {
    fileSelCtrl.uiObjects[26].durationFP = 0;
    fileSelCtrl.uiObjects[26].pos.x = (groupCreate_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[26].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[27].durationFP = 0;
    fileSelCtrl.uiObjects[27].pos.x = (groupCreate_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[27].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[28].durationFP = 0;
    fileSelCtrl.uiObjects[28].pos.x = (groupCreate_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[28].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[29].durationFP = 0;
    fileSelCtrl.uiObjects[29].pos.x = (groupCreate_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[29].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[23].durationFP = 0;
    fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&groupCreate_row0Object0, groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row0Object1, groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row1Object0, groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&groupCreate_row1Object1, groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// groupCreateUIView::move(3) (0x020ab968): slides the list objects out to the right
void groupCreateUIView_move_out_return(GroupCreateUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&groupCreate_row0Object0, (groupCreate_slidePositionTable[0].x + 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row0Object1, (groupCreate_slidePositionTable[0].x + 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row1Object0, (groupCreate_slidePositionTable[1].x + 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row1Object1, (groupCreate_slidePositionTable[1].x + 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

// groupCreateUIView::move(1) (0x020aba60): slides the list objects out to the left
void groupCreateUIView_move_out(GroupCreateUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&groupCreate_row0Object0, (groupCreate_slidePositionTable[0].x - 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row0Object1, (groupCreate_slidePositionTable[0].x - 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row1Object0, (groupCreate_slidePositionTable[1].x - 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&groupCreate_row1Object1, (groupCreate_slidePositionTable[1].x - 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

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
