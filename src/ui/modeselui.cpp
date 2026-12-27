// modeSelUIView: the mode select view of a save file (start, copy and remove).

#include "ui/modeselui_view.h"
#include "engine/functions.h"
#include "global.h"
#include "ui/modeselui.h"
#include "engine/screen_globals.h"
#include "ui/fileselui_view.h"
#include "ui/widget/uiobject.h"
#include "ui/view_motion.h"
#include <stddef.h>
#include "game/clamp_api.h"
#include "game/fs_api.h"
#include "game/keyread.h"
#include "game/bg_info.h"
#include "knife/message/modeselui_main.h"
#include "ui/fileselui.h"
#include "ui/fileselui_move.h"
#include "knife/subtask/subtask_dialog.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"
#include "game/setbg.h"
#include "knife/subtask/subtask.h"
#include "ui/setuptext.h"
#include "knife/app/knife_app.h"
#include "ui/shared_menu_state.h"

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

void modeSelUIView_initialize(ModeSelUIView *self) {
    if ((uiViewGuards.modeSelectPlayStyle & 1) == 0) {
        ::new (&modeSelPlayStyleView) playStyleSelUIView;
        uiViewGuards.modeSelectPlayStyle |= 1;
    }

    basedUIView_initialize(&self->base);
    self->child = &modeSelPlayStyleView;
    self->cursor = 0;
    self->state = 0;
    self->needsRedraw = 0;
    self->base.viewId = 1;
    self->child->vfunc0();
    self->savedPosYCount = 0;
}

#pragma use_simple_stdpnew reset

// modeSelUIView::viewWillApper() (0x020a8ff0): pushes the child view when the lobby flag is set, otherwise resets the
// cursor and shows the mode select message
void modeSelUIView_viewWillApper(ModeSelUIView *self) {
    if (screenFlags.lobbyResult != 0) {
        basedUIView_push_view(&fileSelCtrl.base, self->child);
    } else {
        self->state = 1;
        self->step = 0;
        self->cursor = 0;
        self->pendingMessageId = 0;
        knife_title_dialogDisp(0x835);
    }
}

// modeSelUIView::leave() (0x020a9048): the default leave, which only removes the title dialog
void modeSelUIView_leave(ModeSelUIView *self) {
    knife_title_dialogDelete();
}

// modeSelUIView::updateApper() (0x020a9054): runs modeSelUIView_moveIn on the view and returns state 2
s32 modeSelUIView_updateApper(void *self) {
    modeSelUIView_moveIn(self);
    return 2;
}

// modeSelUIView::updateDisapper() (0x020a9064): state 0 starts the move out (move(1) and every UIObject slides to its
// off screen position), state 1 waits until the move is over, flags the objects, pops the view and shows the next
// message. Afterwards the oam entries of the three buttons are refreshed.
s32 modeSelUIView_updateDisapper(void *selfPtr) {
    ModeSelUIView *self = (ModeSelUIView *)selfPtr;
    ModeSelIndexTable oamIds = modeSelLeaveButtonIds;
    ModeSelIndexTable labelIds = modeSelLeaveRowIds;
    u8 *labels;
    FileSelUIViewCtrl *ctrl;
    u32 i;
    s32 j;

    labels = labelIds.ids;
    switch (self->step) {
    case 0:
        modeSelUIView_moveOut(self);
        UIObject_movePos(&fileSelTitleObjectA, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelTitleObjectB, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        for (i = 0; i < 3; i++) {
            UIObject_movePos(&fileSelUIObjects[(u8)i], fileSelLabelPos[i].x << 12, fileSelLabelPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(&fileSelUIObjects[labels[i * 2]], fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(&fileSelUIObjects[labels[i * 2 + 1]], fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        }
        self->step++;
        break;
    case 1:
        if (UIObject_getDurationRatio(&modeSelButtonObject) == 0x1000) {
            for (i = 0; i < 3; i++) {
                fileSelUIObjects[(u8)i].visible = 1;
                fileSelUIObjects[labels[i * 2]].visible = 1;
                fileSelUIObjects[labels[i * 2 + 1]].visible = 1;
            }
            ((FileSelUIView *)self->base.parent)->needsRedraw = 1;
            basedUIView_pop_view(self->base.parent);
            knife_title_dialogDisp(0x834);
        }
        break;
    }
    ctrl = &fileSelCtrl;
    for (j = 0; j < 3; j++) {
        if ((s8)self->cursor == j) {
            fileSelUIViewCtrl_addOamEntry_0ad964(ctrl, oamIds.ids[j * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(ctrl, oamIds.ids[j * 2 + 1]);
        }
    }
    return 0;
}

// modeSelUIView_move (0x020a92e0): moves the three mode buttons and their labels in (step 0) or out (step 1). The
// order table holds the indices of the six UI objects, in pairs per button; sViewMoveFrames/sViewLeaveFrames are the two
// animation durations and modeSelButtonPos the x/y pairs of the button slots.

typedef struct MoveOrder {
    u8 ids[6];
} MoveOrder;

extern const MoveOrder modeSelMoveButtonIds;
extern const s32 modeSelButtonPos[6];

void modeSelUIView_move(ModeSelUIView *self, s32 step) {
    MoveOrder order = modeSelMoveButtonIds;
    UIObject *a;
    s32 y;
    u32 i;
    s32 duration;
    u32 k;
    UIObject *b;
    s32 x;

    switch (step) {
    case 0: {
        s32 zero = 0;
        duration = sViewMoveFrames;

        for (i = 0; i < 3; i++) {
            b = &fileSelUIObjects[order.ids[2 * i + 1]];
            a = &fileSelUIObjects[order.ids[2 * i]];
            a->visible = 1;
            b->visible = 1;
            a->durationFP = zero;
            y = modeSelButtonPos[2 * i + 1];
            x = modeSelButtonPos[2 * i] << 12;
            a->pos.x = x;
            a->pos.y = (0x90 + y) << 12;
            b->durationFP = zero;
            b->pos.x = x;
            b->pos.y = (0x90 + y) << 12;
            UIObject_movePos(a, x, y << 12, duration, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(b, x, y << 12, duration, ANIMATION_CURVE_EASE_OUT);
        }
        break;
    }
    case 1: {
        duration = sViewLeaveFrames;
        for (k = 0; k < 3; k++) {
            y = (modeSelButtonPos[k * 2 + 1] + 0x90) << 12;
            b = &fileSelUIObjects[order.ids[k * 2 + 1]];
            a = &fileSelUIObjects[order.ids[k * 2]];
            x = modeSelButtonPos[2 * k] << 12;
            UIObject_movePos(a, x, y, duration, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(b, x, y, duration, ANIMATION_CURVE_EASE_IN);
        }
    }
    }
}

// modeSelUIView_moveIn (0x020a9494): modeSelUIView::move(0)
void modeSelUIView_moveIn(void *self) {
    modeSelUIView_move((ModeSelUIView *)self, 0);
}

// modeSelUIView_moveOut (0x020a94a4): modeSelUIView::move(1)
void modeSelUIView_moveOut(void *self) {
    modeSelUIView_move((ModeSelUIView *)self, 1);
}

#define CTRL (&fileSelCtrl)

static inline UIObject *getCtrlObject(FileSelUIViewCtrl *ctrl, s32 index) {
    return &ctrl->uiObjects[index];
}

static inline void setObjectVisible(UIObject *object, u8 visible) {
    object->visible = visible;
}

// modeSelUIView::updateMain() (0x020a94b4): the three items of the mode select screen (step is the state, cursor the
// item under the cursor)
s32 modeSelUIView_updateMain(void *arg) {
    ModeSelUIView *self = (ModeSelUIView *)arg;
    ModeSelIndexTable rowsA = modeSel_oamPairTable;
    ModeSelIndexTable rowsB = modeSel_objectPairTable;
    ModeSelNeighbors nbr = modeSel_neighborTable;
    s32 result = 0;
    s32 i;
    u32 j;
    s32 next;
    s32 dur;

    switch (self->step) {
    case 0:
        for (j = 0; j < 3; j++) {
            if (j == fileSelCtrl.selectedSlot) {
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2]), 1);
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2 + 1]), 1);
                setObjectVisible(getCtrlObject(CTRL, (u8)j), 1);
            } else {
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2]), 0);
                setObjectVisible(getCtrlObject(CTRL, rowsB.ids[j * 2 + 1]), 0);
                setObjectVisible(getCtrlObject(CTRL, (u8)j), 0);
            }
        }
        if (UIObject_getDurationRatio(&modeSelButtonObject) != 0x1000) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[1]);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[3]);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[5]);
            return 0;
        }
        switch (keysPressed) {
        case 0x40:
            next = nbr.next[(s8)self->cursor * 4];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 0x80:
            next = nbr.next[(s8)self->cursor * 4 + 1];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 0x20:
            next = nbr.next[(s8)self->cursor * 4 + 2];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 0x10:
            next = nbr.next[(s8)self->cursor * 4 + 3];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 2:
            SoundReq(0x44);
            result = 3;
            break;
        case 1:
            SoundReq(0x3e);
            if ((s8)self->cursor == 0) {
                modeSelUIView_moveOut(self);
                dur = sPanelLeaveFrames;
                UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                fileSelUIView_moveInReturn(self->base.parent);
                {
                    FileSelUIView *parent = (FileSelUIView *)self->base.parent;
                    u32 *list = &parent->savedStateCount;
                    u32 pos = list[0];
                    u32 *slot = list + 1 + pos;
                    list[0] = pos + 1;
                    *slot = 1;
                }
                self->step = 0x19;
            } else if ((s8)self->cursor == 1) {
                switch (fsFileCount()) {
                case 0:
                    subtask_dialogCreate(0, 0, 0, 0);
                    self->step = 5;
                    break;
                case 3:
                    subtask_dialogCreate(1, 0, 0, 0);
                    self->step = 5;
                    break;
                default:
                    modeSelUIView_moveOut(self);
                    dur = sPanelLeaveFrames;
                    UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    self->step = 0x14;
                    break;
                }
            } else if ((s8)self->cursor == 2) {
                if (fsFileCount() != 0) {
                    modeSelUIView_moveOut(self);
                    dur = sPanelLeaveFrames;
                    UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    self->step = 0xa;
                } else {
                    subtask_dialogCreate(2, 0, 0, 0);
                }
            }
            break;
        }
        clamp_s8(self->cursor, 0, 2);
        CTRL->uiObjects[3].durationFP = 0;
        CTRL->uiObjects[3].pos.x = modeSel_cursorPosTable[(s8)self->cursor].x << 12;
        CTRL->uiObjects[3].pos.y = modeSel_cursorPosTable[(s8)self->cursor].y << 12;
        fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        break;
    case 5:
        CTRL->uiObjects[23].visible = 0;
        if (keysPressed == 1) {
            CTRL->uiObjects[23].visible = 1;
            subtask_dialogDelete();
            self->step = 0;
        }
        break;
    case 10:
        if (UIObject_getDurationRatio(&modeSelButtonObject) == 0x1000) {
            result = 5;
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(&modeSelButtonObject) == 0x1000) {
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
        if ((s8)self->cursor == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[i * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rowsA.ids[i * 2 + 1]);
        }
    }
    return result;
}

// modeSelUIView::updateCopyFileselScreen() (0x020a9aa0): when the screen is marked dirty, redraws the two BG screens of
// the copy target list (one 10 column name field and 3 cell icon per file, the chosen row in another palette, unused
// rows cleared) and sends them
void modeSelUIView_updateCopyFileselScreen(ModeSelUIView *self) {
    u8 *buffer;
    u32 slot;
    u32 count;
    u32 column;
    s32 drawn;
    ModeSelWork **work = (ModeSelWork **)&subTaskWork;
    ScreenResources *resources;
    u8 **bg1Ref;
    u8 **bg2Ref;

    if (self->needsRedraw == 0) {
        return;
    }
    self->needsRedraw = 0;
    resources = &screenResources;
    bg1Ref = (u8 **)&fileSelBuffers.bg1;
    bg2Ref = &fileSelBg2Buffer;
    MIi_CpuCopyFast(resources->bg[1].info.scrChunk->rawData, *bg1Ref, 0x600);
    MIi_CpuCopyFast(resources->bg[2].info.scrChunk->rawData, *bg2Ref, 0x600);
    (*work)->bgBuffer = *bg1Ref;
    buffer = *bg2Ref;
    drawn = 0;
    for (slot = 0; slot < self->fileCount; slot++, drawn++) {
        for (column = 0; column < 10; column++) {
            set_bg_char_8_8(buffer, column + 8, (slot * 6) + 6, 0xd, 0x22);
            set_bg_char_8_8(buffer, column + 8, (slot * 6) + 7, 0xd, 0x42);
        }
        for (column = 0; column < 3; column++) {
            set_bg_char_8_8(buffer, column + 0x1a, (slot * 6) + 4, 4, 2);
            set_bg_char_8_8(buffer, column + 0x1a, (slot * 6) + 5, 4, 0x22);
        }
        if (self->cursor == slot) {
            set_bg_pal_xywh(buffer, 2, (slot * 6) + 4, 0x1c, 4, 4);
        } else {
            set_bg_pal_xywh(buffer, 2, (slot * 6) + 4, 0x1c, 4, 3);
        }
        subtask_redraw_text(drawn);
    }
    for (count = self->fileCount; count < 3; count++) {
        set_bg_NULL_xywh(buffer, 2, count * 6 + 4, 0x1c, 4);
    }
    DC_FlushRange((*work)->bgBuffer, 0x600);
    subTaskSendScr(1, (*work)->bgBuffer, 0, 0x600);
    DC_FlushRange(buffer, 0x600);
    subTaskSendScr(2, buffer, 0, 0x600);
}

// modeSelUIView::setupTextRender() (0x020a9ce0): centres the common text (message 0x84f) on the two option targets,
// registers the targets with the text renderer and sends the cell buffer to the BG
void modeSelUIView_setupTextRender(ModeSelUIView *self) {
    u32 i;
    s32 width;
    s32 half;
    UIViewTextTarget *target;
    u8 **cellBufferRef;

    Knife_Message_CleanupTextRenderer();
    width = knife_GetFontStrWidth_04c2e0(0x84f, 0, &KnifeApp_getInstance()->screenTokenizer);
    half = (0x100 - width) / 2;
    cellBufferRef = &fileSelBuffers.cells;
    for (i = 0; i < 2; i++) {
        target = &viewTextTargets[i];
        target->msgId = 0x84f;
        target->column = half / 8;
        target->offsetX = half % 8;
        target->row = i * 6 + 5;
        target->offsetY = 2;
        target->height = 0xe;
        target->cellBase = *cellBufferRef + target->cellIndex * 0x20;
    }
    viewTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&viewTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      (Knife::Message::IExTextGetter *)(KnifeTextProvider *)(fileSelUIView *)self->base.parent);
    DC_FlushRange(*cellBufferRef + 0x6400, 0xa80);
    subTaskSendBgChar(1, *cellBufferRef + 0x6400, 0x6400, 0xa80);
}

// modeSelUIView::updateCopy() (0x020a9e0c, size 0x6a0): the copy screen of the file select. State 0 opens the list of
// free target files, 5 moves the cursor and starts or cancels the copy, 10 copies and returns to the file view, 0xf
// waits for the closing animation.

static inline void setPosNow(UIObject *obj, s32 x, s32 y) {
    obj->durationFP = 0;
    obj->pos.x = x;
    obj->pos.y = y;
}

static inline void setPosPoint(UIObject *obj, const ModeSelPoint *point) {
    obj->durationFP = 0;
    obj->pos.x = point->x << 12;
    obj->pos.y = point->y << 12;
}

static inline void setRowVisible(u8 index, u8 visible) {
    fileSelUIObjects[index].visible = visible;
}

static inline void pushPosY(ModeSelUIView *self, s32 y) {
    self->savedPosY[self->savedPosYCount++] = y;
}

s32 modeSelUIView_updateCopy(void *selfPtr) {
    ModeSelUIView *self = (ModeSelUIView *)selfPtr;
    ModeSelIndexTable rows = modeSelCopyRowIds;
    s8 oldChoice = self->cursor;
    s32 i;
    s32 count;

    switch (self->step) {
    case 0:
        ((FileSelUIView *)self->base.parent)->isListHidden = 1;
        pushPosY(self, CTRL->uiObjects[55].pos.y);
        pushPosY(self, CTRL->uiObjects[56].pos.y);
        CTRL->uiObjects[30].visible = 1;
        setPosPoint(&CTRL->uiObjects[55], &fileSelTitlePos);
        setPosPoint(&CTRL->uiObjects[56], &fileSelTitlePos);
        setPosNow(&CTRL->uiObjects[30], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12);
        UIObject_movePos(&modeSelCopyPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12,
                         sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12,
                         sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        self->cursor = 0;
        self->fileCount = 3 - fsFileCount();
        for (i = 0, count = 0; i < 3; i++) {
            if (fsFileCheck((u8)i) == 0) {
                self->fileSlots[count] = i;
                setPosNow(&fileSelUIObjects[rows.ids[i * 2]], fileSelRowPos[count].x << 12, fileSelRowPos[count].y << 12);
                setPosNow(&fileSelUIObjects[rows.ids[i * 2 + 1]], fileSelRowPos[count].x << 12, fileSelRowPos[count].y << 12);
                fileSelUIObjects[rows.ids[i * 2]].visible = 1;
                fileSelUIObjects[rows.ids[i * 2 + 1]].visible = 1;
                count++;
            }
        }
        self->step = 5;
        knife_title_dialogDisp(0x836);
        modeSelUIView_setupTextRender(self);
        self->needsRedraw = 1;
        break;
    case 5:
        if (UIObject_getDurationRatio(&modeSelCopyPanel) == 0x1000) {
            switch (keysPressed) {
            case 0x40:
                self->cursor--;
                break;
            case 0x80:
                self->cursor++;
                break;
            case 2:
                SoundReq(0x44);
                UIObject_movePos(&modeSelCopyPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12,
                                 sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12,
                                 sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.ids[k * 2], 0);
                    setRowVisible(rows.ids[k * 2 + 1], 0);
                }
                self->step = 0xf;
                break;
            case 1:
                self->step = 10;
                self->timer = 0x3c;
                subtask_dialogCreate(3, 0, 0, 0);
                *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
                CTRL->uiObjects[30].visible = 0;
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.ids[k * 2], 0);
                    setRowVisible(rows.ids[k * 2 + 1], 0);
                }
                break;
            }
            clamp_s8(self->cursor, 0, self->fileCount - 1);
            if (self->cursor != oldChoice) {
                self->needsRedraw = 1;
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = fileSelCursorPosX[self->cursor][0] << 12;
            CTRL->uiObjects[3].pos.y = fileSelCursorPosY[self->cursor][0] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 10:
        CTRL->uiObjects[23].visible = 0;
        if (self->timer == 0x1e) {
            fsCopyFile(fileSelCtrl.selectedSlot, self->fileSlots[oldChoice]);
        }
        if (--self->timer == 0) {
            // drop the two saved positions
            self->savedPosYCount--;
            self->savedPosYCount--;
            CTRL->uiObjects[23].visible = 1;
            CTRL->uiObjects[55].durationFP = 0;
            CTRL->uiObjects[55].pos.x = fileSelTitlePos.x << 12;
            CTRL->uiObjects[55].pos.y = fileSelTitlePos.y << 12;
            CTRL->uiObjects[56].durationFP = 0;
            CTRL->uiObjects[56].pos.x = fileSelTitlePos.x << 12;
            CTRL->uiObjects[56].pos.y = fileSelTitlePos.y << 12;
            FileSelUIView *parent = (FileSelUIView *)self->base.parent;
            basedUIView_pop_view(&parent->base);
            parent->isListHidden = 0;
            parent->needsRedraw = 1;
            parent->cursor = 0;
            parent->base.enter();
            self->cursor = 0;
            subtask_dialogDelete();
            return 0;
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(&modeSelCopyPanel) == 0x1000) {
            UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12,
                             sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            CTRL->uiObjects[56].pos.y = self->savedPosY[--self->savedPosYCount];
            CTRL->uiObjects[55].pos.y = self->savedPosY[--self->savedPosYCount];
            s32 y = -CTRL->uiObjects[56].pos.y >> 12;
            ((FileSelUIView *)self->base.parent)->isListHidden = 0;
            fileSelUIView_resetFileTagPos((FileSelUIView *)self->base.parent, 0, y);
            fileSelUIView_resetLinkPos((FileSelUIView *)self->base.parent, 0, y);
            ((FileSelUIView *)self->base.parent)->needsRedraw = 1;
            fileSelUIView_setupTextRender((FileSelUIView *)self->base.parent);
            modeSelUIView_moveIn(self);
            self->pendingMessageId = 0x835;
            return 2;
        }
        break;
    case 0x14:
        break;
    }
    modeSelUIView_updateCopyFileselScreen(self);
    for (s32 n = 0; n < self->fileCount; n++) {
        u8 slot = self->fileSlots[n];
        if (self->cursor == n) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[slot * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[slot * 2 + 1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x1e);
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
    return 0;
}

static inline void showObject(UIObject *obj, s32 x, s32 y) {
    obj->visible = 1;
    obj->durationFP = 0;
    obj->pos.x = x << 12;
    obj->pos.y = y << 12;
}

static inline void finishRemove(ModeSelUIView *self, s32 x, s32 y, s32 duration) {
    self->pendingMessageId = 0x835;
    UIObject_movePos(&fileSelListPanel, x, y, duration, ANIMATION_CURVE_EASE_OUT);
}

// modeSelUIView::updateRemove() (0x020aa4ac): the confirmation screen for removing a file (step is the state,
// cursor the cursor on yes / no, timer a frame timer)
s32 modeSelUIView_updateRemove(void *selfPtr) {
    ModeSelUIView *self = (ModeSelUIView *)selfPtr;
    ModeSelPairs pairs = modeSelRemoveYesNoIds;
    ModeSelIndexTable labels = modeSelRemoveRowIds;
    s32 next = 0;
    s8 oldCursor = self->cursor;
    u32 i;

    switch (self->step) {
    case 0:
        for (i = 0; i < 2; i++) {
            UIObject *obj = &fileSelUIObjects[pairs.pair[i][0]];
            obj->visible = 1;
            obj->durationFP = 0;
            obj->pos.x = modeSelRemoveYesNoPos[i].x << 12;
            obj->pos.y = (modeSelRemoveYesNoPos[i].y + 0x40) << 12;
            UIObject_movePos(obj, modeSelRemoveYesNoPos[i].x << 12, modeSelRemoveYesNoPos[i].y << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            obj = &fileSelUIObjects[pairs.pair[i][1]];
            obj->visible = 1;
            obj->durationFP = 0;
            obj->pos.x = modeSelRemoveYesNoPos[i].x << 12;
            obj->pos.y = (modeSelRemoveYesNoPos[i].y + 0x40) << 12;
            UIObject_movePos(obj, modeSelRemoveYesNoPos[i].x << 12, modeSelRemoveYesNoPos[i].y << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        }
        showObject(&CTRL->uiObjects[31], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_movePos(&modeSelRemovePanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        knife_title_dialogDisp(0x838);
        self->step = 5;
        self->cursor = 0;
        break;
    case 5:
        if (UIObject_getDurationRatio(&fileSelUIObjects[pairs.pair[0][0]]) != 0x1000) {
            break;
        }
        switch (keysPressed) {
        case 2:
            self->step = 0x14;
            break;
        case 0x20:
            self->cursor--;
            break;
        case 0x10:
            self->cursor++;
            break;
        case 1:
            if (self->cursor == 0) {
                self->step = 0x14;
            } else if (self->cursor == 1) {
                *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
                self->step = 0xf;
                self->timer = 0x3c;
                subtask_dialogCreate(7, 0, 0, 0);
                for (s32 j = 0; j < 2; j++) {
                    setRowVisible(pairs.pair[j][0], 0);
                    setRowVisible(pairs.pair[j][1], 0);
                }
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(labels.ids[k * 2], 0);
                    setRowVisible(labels.ids[k * 2 + 1], 0);
                    setRowVisible(k, 0);
                }
                CTRL->uiObjects[31].visible = 0;
                CTRL->uiObjects[23].visible = 0;
            }
            break;
        }
        clamp_s8(self->cursor, 0, 1);
        if (oldCursor != self->cursor) {
            SoundReq(0x3d);
        }
        CTRL->uiObjects[3].durationFP = 0;
        CTRL->uiObjects[3].pos.x = modeSelRemoveCursorPos[self->cursor].x << 12;
        CTRL->uiObjects[3].pos.y = modeSelRemoveCursorPos[self->cursor].y << 12;
        fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        break;
    case 0xf:
        if (self->timer == 0x1e) {
            fsDeleteFile(fileSelCtrl.selectedSlot);
        }
        if (--self->timer == 0) {
            self->timer = 2;
            self->step = 0x10;
            subtask_dialogDelete();
        }
        break;
    case 0x10:
        if (--self->timer == 0) {
            FileSelUIView *view = (FileSelUIView *)self->base.parent;

            basedUIView_pop_view(&view->base);
            view->isListHidden = 0;
            view->needsRedraw = 1;
            view->cursor = 0;
            view->base.enter();
            self->cursor = 0;
        }
        break;
    case 0x14:
        for (u32 m = 0; m < 2; m++) {
            UIObject_movePos(&fileSelUIObjects[pairs.pair[m][0]], modeSelRemoveYesNoPos[m].x << 12, (modeSelRemoveYesNoPos[m].y + 0x40) << 12,
                             sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(&fileSelUIObjects[pairs.pair[m][1]], modeSelRemoveYesNoPos[m].x << 12, (modeSelRemoveYesNoPos[m].y + 0x40) << 12,
                             sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        }
        UIObject_movePos(&modeSelRemovePanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                         ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                         ANIMATION_CURVE_EASE_IN);
        SoundReq(0x44);
        self->step = 0x19;
        break;
    case 0x19:
        if (UIObject_getDurationRatio(&fileSelUIObjects[pairs.pair[0][0]]) == 0x1000) {
            next = 1;
            finishRemove(self, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames);
        }
        break;
    }
    for (s32 n = 0; n < 2; n++) {
        if (self->cursor == n) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, pairs.pair[n][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, pairs.pair[n][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x1f);
    return next;
}

// modeSelUIView::update() (0x020aaaf8): runs the handler of the current state (1 to 5) and stores the state it returns;
// a pending dialog number in pendingMessageId is shown first
void modeSelUIView_update(ModeSelUIView *self) {
    s32 next;

    switch (self->state) {
    case 1:
        next = modeSelUIView_updateApper(self);
        break;
    case 2:
        next = modeSelUIView_updateMain(self);
        break;
    case 3:
        next = modeSelUIView_updateDisapper(self);
        break;
    case 4:
        next = modeSelUIView_updateCopy(self);
        break;
    case 5:
        next = modeSelUIView_updateRemove(self);
        break;
    }
    if (self->pendingMessageId != 0) {
        knife_title_dialogDisp(self->pendingMessageId);
        self->pendingMessageId = 0;
    }
    if (next != 0) {
        self->step = 0;
        self->state = (u8)next;
    }
}

// modeSelUIView slot 2 (0x020aab7c): empty
void modeSelUIView_vfunc2(void *self) {
}
