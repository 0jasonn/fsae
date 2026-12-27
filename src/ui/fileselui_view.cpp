// fileSelUIView: the file select view (setup, appear and leave, the moves, the per-frame state machine, screen
// drawing, the save slot texts and the save states).

#include "engine/functions.h"
#include "engine/multisio_save.h"
#include "game/fs_api.h"
#include "ui/fileselui_view.h"
#include "ui/view_construction.h"
#include "global.h"
#include "engine/screen_globals.h"
#include "ui/fileselui_status_api.h"
#include "knife/subtask/subtask_dialog.h"
#include "ui/setuptext.h"
#include "knife/app/knife_app.h"
#include "ui/fileselui.h"
#include "ui/modeselui.h"
#include "ui/widget/uiobject.h"
#include "knife/message/modeselui_main.h"
#include "ui/shared_menu_state.h"
#include "ui/fileselui_move.h"
#include "knife/message/fileselui.h"
#include "knife/message/groupcreate.h"
#include "ui/view_motion.h"

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

// Placement form of operator new: returns the given address, to construct a view in static storage.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// Constructs the local static child views once, links them to the view and requests the file select music
void fileSelUIView_initialize(FileSelUIView *self) {
    if ((uiViewGuards.fileSelectChild & 1) == 0) {
        ::new (&fileSelNameEntryView) nameEntryUIView;
        uiViewGuards.fileSelectChild |= 1;
    }
    if ((uiViewGuards.fileSelectRoot & 1) == 0) {
        ::new (&uiViewGuards.fileSelectBase) basedUIView;
        uiViewGuards.fileSelectRoot |= 1;
    }
    if ((uiViewGuards.fileSelectMode & 1) == 0) {
        ::new (&fileSelModeSelView) modeSelUIView;
        uiViewGuards.fileSelectMode |= 1;
    }
    basedUIView_initialize(&self->base);
    self->baseView = &uiViewGuards.fileSelectBase;
    self->modeSelView = &fileSelModeSelView;
    self->nameEntryView = &fileSelNameEntryView;
    self->base.viewId = 0;
    self->baseView->vfunc0();
    self->modeSelView->vfunc0();
    self->nameEntryView->vfunc0();
    self->cursor = multiSioSelect.index;
    self->state = 0;
    self->savedStateCount = 0;
    self->needsRedraw = 0;
    SoundReq(0x193);
    fsLoadFiles();
    basedUIView_setRootView(&self->base, self->baseView);
}

// fileSelUIView::viewWillApper() (0x020a761c): with the lobby flag set, the first child enters; otherwise the saved
// entry is taken from the list, sent, and the top view enters
void fileSelUIView_viewWillApper(FileSelUIView *self) {
    NNSG2dCharacterData *sendEntry;

    if (screenFlags.lobbyResult != 0) {
        ((basedUIView *)self->modeSelView)->enter();
        return;
    }
    s32 empty = (self->savedStateCount == 0);

    if (empty) {
        self->state = 0;
    } else {
        self->savedStateCount--;
        self->state = (u8)((u32 *)self->savedStates)[self->savedStateCount];
        sendEntry = screenResources.bg[1].info.charChunk;
        subTaskSendBgChar(1, sendEntry->pRawData, 0, sendEntry->szByte);
    }
    self->needsRedraw = 1;
    fileSelUIView_setupTextRender(self);
    ((basedUIView *)self->base.viewStack[self->base.stackIndex])->enter();
}

// fileSelUIView::checkSaveStatus() (0x020a76d0): looks at the state of the three save entries; the states 3 and 4 start a
// task chain, 6 and 7 pick a result, and a result shows the status through subtask_dialogCreate
s32 fileSelUIView_checkSaveStatus(void *self) {
    u8 i;
    s32 result;
    MultiSioEntry *entry;

    result = 0;
    for (i = 0; i < 3; i++) {
        entry = &saveSlots[i];
        switch (entry->status) {
        case 3:
        case 4:
            Task_Chain(11);
            break;
        case 7:
            result = 5;
            break;
        case 6:
            result = 4;
            break;
        }
    }
    if (result == 0) {
        return 0;
    }
    subtask_dialogCreate(result, (u8)(i + 1), 0, 0);
    return 1;
}

// fileSelUIView::setupTextRender() (0x020a777c): lays out the three save slot texts. A slot with a save uses the file
// name text, an empty one the common text (message 0x84f) centred on the screen; then the targets are registered with
// the text renderer and the cell buffer is sent to the BG
void fileSelUIView_setupTextRender(FileSelUIView *self) {
    s32 width;
    s32 half;
    u32 i;
    UIViewTextTarget *target;
    s32 column;
    u8 **cellBufferRef;

    Knife_Message_CleanupTextRenderer();
    width = knife_GetFontStrWidth_04c2e0(0x84f, 0, &KnifeApp_getInstance()->screenTokenizer);
    half = (0x100 - width) / 2;
    column = half / 8;
    cellBufferRef = &fileSelBuffers.cells;
    for (i = 0; i < 3; i++) {
        target = &viewTextTargets[i];
        if (fsFileCheck(i)) {
            target->msgId = 0x2328 + i;
            target->column = 8;
            target->offsetX = 0;
            target->row = i * 6 + 4;
            target->offsetY = 3;
            target->height = 0xb;
        } else {
            target->msgId = 0x84f;
            target->column = column;
            target->offsetX = half % 8;
            target->row = i * 6 + 5;
            target->offsetY = 2;
            target->height = 0xe;
        }
        target->cellBase = *cellBufferRef + target->cellIndex * 0x20;
    }
    viewTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&viewTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      (Knife::Message::IExTextGetter *)(KnifeTextProvider *)(fileSelUIView *)self);
    DC_FlushRange(*cellBufferRef + 0x6400, 0xa80);
    subTaskSendBgChar(1, *cellBufferRef + 0x6400, 0x6400, 0xa80);
}

// Pointers to the objects of the file select view (8 entries from +0x0c) and the index of the focused one (+0x2c)
typedef struct FileSelUIViewRefs {
    u8 unk_00[0x0c];
    void *objects[8];  // 0x0c
    s8 focus;          // 0x2c
} FileSelUIViewRefs;

// fileSelUIView::viewDidDisapper() (0x020a78f4): calls the virtual slot 4 of the focused object, then cleans up the
// text renderer
void fileSelUIView_viewDidDisapper(void *a) {
    FileSelUIViewRefs *self = (FileSelUIViewRefs *)a;
    void *obj;
    void **vtbl;

    obj = self->objects[self->focus];
    vtbl = *(void ***)obj;
    ((void (*)(void *))vtbl[4])(obj);
    Knife_Message_CleanupTextRenderer();
}

// The two tag objects (indices into fileSelUIObjects) of each of the three file slots (rodata)
typedef struct FileTagSlotPairs {
    u8 slot[3][2];
} FileTagSlotPairs;

extern const FileTagSlotPairs fileSelResetRowIds;

static inline void SetPosNow(UIObject *o, s32 x, s32 y) {
    o->durationFP = 0;
    o->pos.x = x;
    o->pos.y = y;
}

// fileSelUIView::resetFileTagPos(long, long) (0x020a7918): puts the two tag objects of each slot at the slot's position
// moved by (x, y), in 16.12 fixed point, and stops their moves
void fileSelUIView_resetFileTagPos(FileSelUIView *self, s32 x, s32 y) {
    FileTagSlotPairs pairs = fileSelResetRowIds;
    u32 i;

    for (i = 0; i < 3; i++) {
        SetPosNow(&fileSelUIObjects[pairs.slot[i][0]], (x + fileSelRowPos[i].x) << 12, (y + fileSelRowPos[i].y) << 12);
        SetPosNow(&fileSelUIObjects[pairs.slot[i][1]], (x + fileSelRowPos[i].x) << 12, (y + fileSelRowPos[i].y) << 12);
    }
}

// fileSelUIView::move (0x020a7a60) and its wrappers for the move kinds 0 to 3 (0x020a8138 to 0x020a8168). The mode 2
// wrapper at 0x020a8158 carries the symbol name fileSelUIView_moveInReturn.

#define CTRL (&fileSelCtrl)

// Puts an object at a pixel position and stops its move
static inline void UIObject_setPos(UIObject *obj, s32 x, s32 y) {
    obj->durationFP = 0;
    obj->pos.x = x << 12;
    obj->pos.y = y << 12;
}

// fileSelUIView::resetLinkPos (0x020a79d8): puts the first three label objects at their target positions, moved by (x, y)
void fileSelUIView_resetLinkPos(FileSelUIView *self, s32 x, s32 y) {
    UIObject_setPos(&CTRL->uiObjects[0], fileSelLabelPos[0].x + x, fileSelLabelPos[0].y + y);
    UIObject_setPos(&CTRL->uiObjects[1], fileSelLabelPos[1].x + x, fileSelLabelPos[1].y + y);
    UIObject_setPos(&CTRL->uiObjects[2], fileSelLabelPos[2].x + x, fileSelLabelPos[2].y + y);
}

// fileSelUIView::move(long) (0x020a7a60): slides the file select objects. 0 moves everything in (the title objects
// from the left, the file rows from the right), 1 moves them in again after the selected file (offset by the slot),
// 2 and 3 move them out (towards the left, respectively towards the right). The view itself is not used. The loop
// counters are separate variables: one shared counter gives other registers in case 1.
void fileSelUIView_move(void *self, s32 mode) {
    s32 frames;
    s32 slotOffset;
    s32 x;
    ModeSelIndexTable rows = fileSelMoveRowIds;

    switch (mode) {
    case 0:
        CTRL->uiObjects[4].visible = 1;
        CTRL->uiObjects[23].visible = 1;
        UIObject_setPos(&CTRL->uiObjects[54], fileSelTitlePos.x, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[55], fileSelTitlePos.x - 0x100, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[56], fileSelTitlePos.x - 0x100, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[4], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[23], sListPanelPos[0], sListPanelPos[1] + sListPanelHiddenY);
        UIObject_movePos(&fileSelTitleObjectA, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames,
                         ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelTitleObjectB, fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames,
                         ANIMATION_CURVE_EASE_OUT);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            UIObject *nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            labelObj->visible = 1;
            rowObj->visible = 1;
            nameObj->visible = 1;
            labelObj->durationFP = 0;
            labelObj->pos.x = (fileSelLabelPos[i].x + 0x100) << 12;
            labelObj->pos.y = fileSelLabelPos[i].y << 12;
            rowObj->durationFP = 0;
            rowObj->pos.x = (fileSelRowPos[i].x + 0x100) << 12;
            rowObj->pos.y = fileSelRowPos[i].y << 12;
            nameObj->durationFP = 0;
            nameObj->pos.x = (fileSelRowPos[i].x + 0x100) << 12;
            nameObj->pos.y = fileSelRowPos[i].y << 12;
            UIObject_movePos(labelObj, fileSelLabelPos[i].x << 12, fileSelLabelPos[i].y << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(rowObj, fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(nameObj, fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
        }
        break;
    case 1:
        slotOffset = fileSelCtrl.selectedSlot * 0x30;
        x = fileSelTitlePos.x;
        UIObject_setPos(&CTRL->uiObjects[54], x, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[4], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[23], sListPanelPos[0], sListPanelPos[1] + sListPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[55], fileSelTitlePos.x + 0x100, fileSelTitlePos.y + slotOffset);
        UIObject_setPos(&CTRL->uiObjects[56], fileSelTitlePos.x + 0x100, fileSelTitlePos.y + slotOffset);
        frames = sViewMoveFrames;
        UIObject_movePos(&fileSelTitleObjectA, fileSelTitlePos.x << 12, (fileSelTitlePos.y + slotOffset) << 12, frames,
                         ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelTitleObjectB, fileSelTitlePos.x << 12, (fileSelTitlePos.y + slotOffset) << 12, frames,
                         ANIMATION_CURVE_EASE_OUT);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject_setPos(labelObj, fileSelLabelPos[i].x - 0x100, fileSelLabelPos[i].y - slotOffset);
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            UIObject_setPos(rowObj, fileSelRowPos[i].x - 0x100, fileSelRowPos[i].y - slotOffset);
            UIObject *nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            UIObject_setPos(nameObj, fileSelRowPos[i].x - 0x100, fileSelRowPos[i].y - slotOffset);
            UIObject_movePos(labelObj, fileSelLabelPos[i].x << 12, (fileSelLabelPos[i].y - slotOffset) << 12, frames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(rowObj, fileSelRowPos[i].x << 12, (fileSelRowPos[i].y - slotOffset) << 12, frames,
                             ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(nameObj, fileSelRowPos[i].x << 12, (fileSelRowPos[i].y - slotOffset) << 12, sViewMoveFrames,
                             ANIMATION_CURVE_EASE_OUT);
        }
        break;
    case 2:
        frames = sViewMoveFrames;
        x = (fileSelTitlePos.x + 0x100) << 12;
        UIObject_movePos(&fileSelTitleObjectA, x, CTRL->uiObjects[55].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelTitleObjectB, x, CTRL->uiObjects[56].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject_movePos(labelObj, (fileSelLabelPos[i].x - 0x100) << 12, labelObj->pos.y, frames,
                             ANIMATION_CURVE_EASE_IN);
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            x = (fileSelRowPos[i].x - 0x100) << 12;
            UIObject_movePos(rowObj, x, rowObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
            UIObject *const nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            UIObject_movePos(nameObj, x, nameObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    case 3:
        frames = sViewMoveFrames;
        x = (fileSelTitlePos.x - 0x100) << 12;
        UIObject_movePos(&fileSelTitleObjectA, x, CTRL->uiObjects[55].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelTitleObjectB, x, CTRL->uiObjects[56].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12,
                         sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12,
                         sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = &fileSelUIObjects[(u8)i];
            UIObject_movePos(labelObj, (fileSelLabelPos[i].x + 0x100) << 12, labelObj->pos.y, frames,
                             ANIMATION_CURVE_EASE_IN);
            UIObject *rowObj = &fileSelUIObjects[rows.ids[i * 2]];
            x = (fileSelRowPos[i].x + 0x100) << 12;
            UIObject_movePos(rowObj, x, rowObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
            UIObject *nameObj = &fileSelUIObjects[rows.ids[i * 2 + 1]];
            UIObject_movePos(nameObj, x, nameObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    }
}

// Slides the file select objects in (move 0).
void fileSelUIView_moveIn(void *self) {
    fileSelUIView_move(self, 0);
}

// Slides the file select objects in again around the selected file (move 1).
void fileSelUIView_moveOut(void *self) {
    fileSelUIView_move(self, 1);
}

// fileSelUIView::move(2): slides the file select objects out towards the left.
extern "C" void fileSelUIView_moveInReturn(void *self) {
    fileSelUIView_move(self, 2);
}

// Slides the file select objects out: titles to the left, file rows to the right, panels down (move 3).
void fileSelUIView_moveOutReturn(void *self) {
    fileSelUIView_move(self, 3);
}

// fileSelUIView::moveOut_wait() (0x020a8178): true once the first UI object has finished its move (ratio 0x1000)
BOOL fileSelUIView_moveOut_wait(void *self) {
    return UIObject_getDurationRatio(fileSelUIObjects) == 0x1000;
}

// fileSelUIView::update() (0x020a8198): the file select screen: 0 and 1 move the objects in, 5
// waits for the move and moves the list panel, 6 checks the save status, 10 lets the player choose a file (the
// cursor is the selected row), 0xf and 0x10 wait for the move out, 0x1e and 0x1f show the error of a broken file.
void fileSelUIView_update(FileSelUIView *self) {
    u32 i;
    s32 row;
    s32 slotOffset;
    s32 y;
    s32 x;
    s32 ty;
    s32 tx;
    s32 frames;
    volatile u32 *dispcnt;
    ModeSelIndexTable rows = fileSelUpdateRowIds;
    UIObject *obj;
    s8 oldCursor;
    s32 curve;

    self->base.viewStack[self->base.stackIndex]->vfunc1();
    switch (self->state) {
    case 0:
        fileSelUIView_moveIn(self);
        self->state = 5;
        knife_title_dialogDisp(0x834);
        break;
    case 1:
        fileSelUIView_moveOut(self);
        self->state = 5;
        if (self->base.viewStack[self->base.stackIndex]->viewId != 1) {
            knife_title_dialogDisp(0x834);
        }
        break;
    case 5:
        dispcnt = (volatile u32 *)0x04001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&fileSelTitleObjectA) == 0x1000) {
            UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            self->state = 6;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&fileSelTopPanel) == 0x1000) {
            self->state = 10;
            if (fileSelUIView_checkSaveStatus(self) != 0) {
                self->state = 0x1e;
                self->timer = 0xb4;
            }
        }
        break;
    case 10:
        if (self->base.viewStack[self->base.stackIndex]->viewId != 1) {
            oldCursor = (s8)self->cursor;
            switch (keysPressed) {
            case 0x80:
                self->needsRedraw = 1;
                self->cursor = oldCursor + 1;
                break;
            case 0x40:
                self->needsRedraw = 1;
                self->cursor = oldCursor - 1;
                break;
            case 2:
                fileSelUIView_moveOutReturn(self);
                SoundReq(0x44);
                self->state = 0xf;
                break;
            case 1:
                SoundReq(0x3e);
                fileSelCtrl.selectedSlot = self->cursor;
                multiSioSelect.index = self->cursor;
                if (fsFileCheck(self->cursor) != 0) {
                    slotOffset = (s8)self->cursor * 0x30;
                    frames = sViewMoveFrames;
                    i = 0;
                    self->needsRedraw = 1;
                    UIObject_movePos(&fileSelTitleObjectA, 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&fileSelTitleObjectB, 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&fileSelCursorObject, fileSelCursorPosX[(s8)self->cursor][0] << 12,
                                     (fileSelCursorPosY[(s8)self->cursor][0] - slotOffset) << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    for (i = 0; i < 3; i++) {
                        UIObject_movePos(&fileSelUIObjects[(u8)i], fileSelLabelPos[i].x << 12, (fileSelLabelPos[i].y - slotOffset) << 12, frames,
                                         ANIMATION_CURVE_EASE_OUT);
                        ty = (fileSelRowPos[i].y - slotOffset) << 12;
                        tx = fileSelRowPos[i].x << 12;
                        UIObject_movePos(&fileSelUIObjects[rows.ids[i * 2]], tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                        UIObject_movePos(&fileSelUIObjects[rows.ids[i * 2 + 1]], tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                    }
                    for (i = 0; i < 3; i++) {
                        if (i != (s8)self->cursor) {
                            fileSelUIObjects[(u8)i].visible = 0;
                            fileSelUIObjects[rows.ids[i * 2]].visible = 0;
                            fileSelUIObjects[rows.ids[i * 2 + 1]].visible = 0;
                        }
                    }
                    basedUIView_push_view((basedUIView *)self, self->modeSelView);
                } else {
                    self->state = 0x10;
                    fileSelUIView_moveInReturn(self);
                    UIObject_movePos(&fileSelTopPanel, sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                }
                break;
            }
            clamp_s8((signed char &)self->cursor, 0, 2);
            if (oldCursor != (s8)self->cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = fileSelCursorPosX[(s8)self->cursor][0] << 12;
            CTRL->uiObjects[3].pos.y = fileSelCursorPosY[(s8)self->cursor][0] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 0xf:
        if (fileSelUIView_moveOut_wait(self)) {
            screenFlags.lobbyResult = 1;
            screenFlags.lobbyNextScreen = 1;
            fileSelCtrl.pendingFlag = 0x83;
            knife_title_dialogDelete();
        }
        break;
    case 0x10:
        if (fileSelUIView_moveOut_wait(self)) {
            ((u32 *)self->savedStates)[self->savedStateCount++] = 1;
            basedUIView_push_view(&fileSelCtrl.base, self->nameEntryView);
        }
        break;
    case 0x1e:
        CTRL->uiObjects[53].durationFP = 0;
        CTRL->uiObjects[53].pos.x = uiWaitDialog_position[0] << 12;
        CTRL->uiObjects[53].pos.y = uiWaitDialog_position[1] << 12;
        if (self->timer == 0) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed & 1) {
                subtask_dialogDelete();
                subtask_dialogCreate(0xf, 0, 0, 0);
                self->timer = 0x3c;
                self->state = 0x1f;
            }
        } else {
            self->timer--;
        }
        break;
    case 0x1f:
        if (self->timer == 0xf) {
            fileSelUIView_errorFileInit(self);
        }
        if (self->timer != 0) {
            self->timer--;
        } else {
            self->state = 6;
            subtask_dialogDelete();
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 4);
    if (self->isListHidden != 0) {
        return;
    }
    fileSelUIView_updateFileselScreen(self);
    for (row = 0; row < 3; row++) {
        if ((s8)self->cursor == row) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[row * 2]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.ids[row * 2 + 1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

extern "C" void *Knife_Message_getCESObject_021770b4(void);
extern "C" void clearSaveData(u8 index);
void Knife_InitialSaveFile(u8 index);
s32 Knife_mediaWrite(void);

// fileSelUIView::errorFileInit() (0x020a88a8): the save entries in state 6 (initial file, then clear) and 8 (clear)
// are cleared to idle, then the media is written
void fileSelUIView_errorFileInit(void *self) {
    MultiSioEntry *base;
    u32 i;
    MultiSioEntry *entry;
    s8 state;

    base = saveSlots;
    for (i = 0; i < 3; i++) {
        entry = &base[i];
        state = entry->status;
        switch (state) {
        case 6:
            Knife_InitialSaveFile((u8)i);
            /* fall through */
        case 8:
            clearSaveData((u8)i);
            entry->status = 0;
            break;
        }
    }
    Knife_mediaWrite();
}

// fileSelUIView_updateFileselScreen(FileSelUIView *) (0x020a8904, size 0x474): redraws the file select screen: the cursor
// entries, the frames and values of the three files, the palette of the selected row, then sends both screens and the
// text characters to VRAM.
void fileSelUIView_updateFileselScreen(FileSelUIView *self) {
    FileSelDrawTable table = fileSel_slotDrawTable;
    MultiSioEntry *file;
    u8 *buffer;
    u32 slot;
    u32 values[10];
    s32 top;
    u8 *bgBuffer;

    for (u32 slot = 0; slot < 3; slot++) {
        if (fsFileCheck(slot)) {
            fileSelUIViewCtrl_addOamEntry_0ad964(&fileSelCtrl, slot);
        }
    }
    if (self->needsRedraw == 0) {
        return;
    }
    self->needsRedraw = 0;
    MI_CpuCopy8((u8 *)screenResources.bg[1].info.scrChunk->rawData, (u8 *)fileSelCtrl.bg1ScreenBuffer, 0x600);
    MI_CpuCopy8((u8 *)screenResources.bg[2].info.scrChunk->rawData, (u8 *)fileSelCtrl.bg2ScreenBuffer, 0x600);
    screenResources.work->bgBuffer = (u8 *)fileSelCtrl.bg1ScreenBuffer;
    buffer = (u8 *)fileSelCtrl.bg2ScreenBuffer;
    for (slot = 0; slot < 3; slot++) {
        MI_CpuFill8(values, 0, sizeof(values));
        if (fsFileCheck(slot)) {
            viewTextTargets[slot].msgId = slot + 0x2328;
            top = slot * 6 + 4;
            set_bg_char_16_16(screenResources.work->bgBuffer, 0x13, top, 3, 0x78);
            set_bg_char_8_8(screenResources.work->bgBuffer, 0x15, slot * 6 + 5, 1, 0x55);
            file = &saveSlots[slot];
            values[0] = file->w18;
            values[1] = file->h06;
            if (file->word00 & 2) {
                values[2] = 1;
            }
            if (file->word00 & 1) {
                values[3] = 1;
            }
            if (file->word00 & 0x200) {
                values[4] = 1;
            }
            if (file->word00 & 0x400) {
                values[5] = 1;
            }
            if (file->word00 & 0x1000) {
                values[6] = 1;
            }
            if ((file->b05 >> 2) & 3) {
                values[7] = (file->b05 >> 2) & 3;
            }
            if (file->b05 & 3) {
                values[8] = file->b05 & 3;
            }
            if ((file->b05 >> 4) & 3) {
                values[9] = (file->b05 >> 4) & 3;
            }
            bgBuffer = screenResources.work->bgBuffer;
            for (u32 column = 0; column < 10; column++) {
                table.entry[column].draw(table.entry[column].x, table.entry[column].y + slot * 6, values[column],
                                         bgBuffer);
            }
        } else {
            for (u32 column = 0; column < 10; column++) {
                set_bg_char_8_8(buffer, column + 8, slot * 6 + 6, 4, 0x22);
                set_bg_char_8_8(buffer, column + 8, slot * 6 + 7, 4, 0x42);
            }
            top = slot * 6 + 4;
            for (u32 column = 0; column < 3; column++) {
                set_bg_char_8_8(buffer, column + 0x1a, slot * 6 + 4, 4, 2);
                set_bg_char_8_8(buffer, column + 0x1a, slot * 6 + 5, 4, 0x22);
            }
        }
        if ((s8)self->cursor == slot) {
            set_bg_pal_xywh(buffer, 2, top, 0x1c, 4, 4);
        } else if (self->base.viewStack[self->base.stackIndex]->viewId == 1) {
            set_bg_NULL_xywh(buffer, 2, slot * 6 + 4, 0x1c, 4);
            set_bg_NULL_xywh(screenResources.work->bgBuffer, 2, slot * 6 + 4, 0x1c, 4);
        } else {
            set_bg_pal_xywh(buffer, 2, top, 0x1c, 4, 3);
        }
        if ((s8)self->cursor == slot || self->base.viewStack[self->base.stackIndex]->viewId != 1) {
            subtask_redraw_text(slot);
        }
    }
    DC_FlushRange(screenResources.work->bgBuffer, 0x600);
    DC_FlushRange(buffer, 0x600);
    subTaskSendScr(1, screenResources.work->bgBuffer, 0, 0x600);
    subTaskSendScr(2, buffer, 0, 0x600);
    DC_FlushRange((u8 *)fileSelCtrl.bgCharBuffer + 0x6400, 0xa80);
    subTaskSendBgChar(1, (u8 *)fileSelCtrl.bgCharBuffer + 0x6400, 0x6400, 0xa80);
}

// fileSelUIView::getText(Knife::Message::Text*, unsigned long, Knife::Message::Language) (0x020a8d78): fills the text
// record for the save entry textId (entries of 0x50 bytes from 9000)
s32 fileSelUIView_getText(void *self, void *text, u32 textId, s32 language) {
    FileSelText *msg = (FileSelText *)text;

    msg->handle = (u32)Knife_Message_getCESObject_021770b4();
    msg->str = (u8 *)saveSlots[textId - 9000].str08;
    msg->kind = 0x10;
    return 1;
}

// Writes the three child views and the state of the view to the buffer and advances the buffer pointer.
void fileSelUIView_serialize(FileSelUIView *self, u8 **buf) {
    self->baseView->serialize(buf);
    self->modeSelView->serialize(buf);
    self->nameEntryView->serialize(buf);

    MI_CpuCopy(&self->cursor, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->state, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->isListHidden, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->needsRedraw, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&self->savedStateCount, *buf, 4);
    *buf += 4;
    MI_CpuCopy(self->savedStates, *buf, 0x20);
    *buf += 0x20;
}

// Reads back what serialize wrote and advances the buffer pointer.
void fileSelUIView_deserialize(FileSelUIView *self, u8 **buf) {
    self->baseView->deserialize(buf);
    self->modeSelView->deserialize(buf);
    self->nameEntryView->deserialize(buf);

    MI_CpuCopy(*buf, &self->cursor, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->state, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->isListHidden, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->needsRedraw, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &self->savedStateCount, 4);
    *buf += 4;
    MI_CpuCopy(*buf, self->savedStates, 0x20);
    *buf += 0x20;
}

// fileSelUIView slot 2 (0x020a8f7c): empty
void fileSelUIView_vfunc2(void *self) {
}
