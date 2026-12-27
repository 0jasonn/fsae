#include "engine/functions.h"
#include "game/keyread.h"
#include "global.h"
#include "sdk/fx/fx.h"
#include "ui/modeselui.h"
#include "ui/nameentry_align.h"
#include "ui/nameentryui.h"
#include "ui/shared_menu_state.h"
#include "ui/view_construction.h"
#include "ui/view_motion.h"
#include "ui/fileselui.h"

#define NAME_CTRL (&fileSelCtrl)

// nameEntryUIView_updateCursor (0x020aea40): the key handling of the name entry screen. Moves the cursor over the
// character grid (5 rows by 13 columns) and the buttons of the bottom row, handles A, B, SELECT, L and R, then moves
// the cursor objects to the selected entry and blinks the name cursor.
void nameEntryUIView_updateCursor(void *selfPtr) {
    nameEntryUIView *self = (nameEntryUIView *)selfPtr;
    s8 prevGroup;
    s8 oldRow;
    s8 oldColumn;
    UIPos2 target;
    UIPos2 from;
    s32 duration;

    self->row = self->selIndex % 5;
    self->column = self->selIndex / 5;
    prevGroup = self->group;
    KeyRepeat();
    oldRow = self->row;
    oldColumn = self->column;
    if (self->cursorMove == 0) {
        switch (keysPressed) {
        case 8:
            nameEntryUIView_setRowCursor(self);
            break;
        case 2:
            if (self->nameLength == 0) {
                nameEntryUIView_moveOut(self);
                self->exitState = 3;
                fileSelCtrl.selectedSlot = 0;
                SoundReq(0x44);
                return;
            }
            nameEntryUIView_backspace(self);
            self->redrawTimer = 8;
            nameEntryUIView_updateScreen(self, 1);
            break;
        case 1:
            nameEntryUIView_pushAKey(self);
            break;
        case 0x200:
            self->charSet--;
            if (self->charSet < 0) {
                self->charSet = 1;
            }
            if (self->group >= 1 && self->group <= 2) {
                self->group--;
                if (self->group == 0) {
                    self->group = 2;
                }
            }
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
            break;
        case 0x100:
            self->charSet++;
            if (self->charSet > 1) {
                self->charSet = 0;
            }
            if (self->group >= 1 && self->group <= 2) {
                self->group++;
                if (self->group > 2) {
                    self->group = 1;
                }
            }
            nameEntryUIView_loadScreen(self);
            nameEntryUIView_keybord_disp(self);
            SoundReq(0x3e);
            break;
        case 0x40:
            if (self->group != 0) {
                nameEntryUIView_clampGroup(self, &self->column);
                self->group = 0;
                SoundReq(0x3d);
            } else {
                self->row = oldRow - 1;
            }
            break;
        case 0x80:
            if (self->group != 0) {
                nameEntryUIView_clampGroup(self, &self->column);
            } else {
                self->row = oldRow + 1;
            }
            break;
        case 0x10:
            if (self->group != 0) {
                self->group++;
                if (self->group >= 5) {
                    self->group = 4;
                } else {
                    SoundReq(0x3d);
                }
            } else {
                self->column = oldColumn + 1;
            }
            break;
        case 0x20:
            if (self->group != 0) {
                self->group--;
                if (self->group == 0) {
                    self->group = 1;
                } else {
                    SoundReq(0x3d);
                }
            } else {
                self->column = oldColumn - 1;
            }
            break;
        }
        if (self->group == 0) {
            if (self->column > 0xc) {
                self->column = 0xc;
            }
            if (self->column < 0) {
                self->column = 0;
            }
            if (self->row > 5) {
                self->row = 5;
            }
            if (self->row < 0) {
                self->row = 0;
            }
            if (oldRow != self->row) {
                SoundReq(0x3d);
            }
            if (oldColumn != self->column) {
                SoundReq(0x3d);
            }
            self->group = nameEntryUIView_getCursorGroup(self, self->row, self->column);
            if (self->group != 0) {
                self->row = 4;
            }
        }
        if (UIObject_getDurationRatio(&fileSelListPanel) == 0x1000) {
            if (self->nameLength == 0) {
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames,
                                 ANIMATION_CURVE_EASE_OUT);
            } else {
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12,
                                 (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
            }
        }
    }
    nameEntryUIView_changeCharSet(self);
    self->selIndex = self->column * 5 + self->row;
    // the casts on target and from keep both positions in memory, as in the original
    *(UIPos2 *)&target = nameEntryUIView_getPosFromSelIndex(self);
    if (self->redrawTimer > 0) {
        self->redrawTimer--;
        if (self->redrawTimer == 0) {
            nameEntryUIView_updateScreen(self, 1);
        }
    }
    if (self->cursorMove == 2 && UIObject_getDurationRatio(&fileSelUIObjects[25]) == 0x1000) {
        self->cursorMove = 0;
        nameEntryUIView_updateScreen(self, 1);
    }
    if (self->cursorMove != 2) {
        if (self->cursorMove != 0) {
            *(UIPos2 *)&from = NAME_CTRL->uiObjects[25].pos;
            s32 ty = target.y;
            s32 dist = FX_Sqrt(((from.x >> 12) - target.x) * ((from.x >> 12) - target.x) +
                               ((from.y >> 12) - ty) * ((from.y >> 12) - ty));
            s32 py = ty << 12;
            s32 px = target.x << 12;
            duration = dist / 768;
            UIObject_movePos(&fileSelUIObjects[25], px, py, duration, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelUIObjects[38], px, py, duration, ANIMATION_CURVE_EASE_OUT);
            self->cursorMove = 2;
        } else {
            NAME_CTRL->uiObjects[25].durationFP = 0;
            NAME_CTRL->uiObjects[25].pos.x = target.x << 12;
            NAME_CTRL->uiObjects[25].pos.y = target.y << 12;
            NAME_CTRL->uiObjects[38].durationFP = 0;
            NAME_CTRL->uiObjects[38].pos.x = target.x << 12;
            NAME_CTRL->uiObjects[38].pos.y = target.y << 12;
        }
    }
    if (prevGroup != self->group && UIObject_getDurationRatio(&fileSelUIObjects[25]) == 0x1000) {
        nameEntryUIView_updateScreen(self, 1);
    }
    if (self->group != 0) {
        if (self->cursorMove == 2) {
            fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x19);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x26);
        }
    } else {
        fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x19);
    }
    if (self->nameLength == 6) {
        return;
    }
    target = nameEntryUIView_getPosFromNameIndex(self);
    NAME_CTRL->uiObjects[37].durationFP = 0;
    NAME_CTRL->uiObjects[37].pos.x = target.x << 12;
    NAME_CTRL->uiObjects[37].pos.y = target.y << 12;
    if (self->blinkTimer < 0x1e) {
        fileSelUIViewCtrl_addOamEntry_0ad964(NAME_CTRL, 0x25);
    }
    if (++self->blinkTimer > 0x3c) {
        self->blinkTimer = 0;
    }
}
