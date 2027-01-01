#include "ui/view_construction.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/effect_state.h"
#include "engine/multisio_save.h"
#include "engine/player.h"
#include "engine/screen_globals.h"
#include "game/bg_info.h"
#include "game/clamp_api.h"
#include "game/fs_api.h"
#include "game/keyread.h"
#include "game/rankingsave.h"
#include "game/setbg.h"
#include "knife/app/knife_app.h"
#include "knife/comm/comm.h"
#include "knife/comm/multisio.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager.h"
#include "knife/message/groupcreate.h"
#include "knife/message/texttags.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_dialog.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/dc_cache.h"
#include "ui/exchange_savedata_api.h"
#include "ui/file_selection_buffers.h"
#include "ui/fileselui.h"
#include "ui/fileselui_tables.h"
#include "ui/groupselectuiview.h"
#include "ui/modeselui.h"
#include "ui/session_flags.h"
#include "ui/setuptext.h"
#include "ui/view_motion.h"
#include "ui/widget/uiobject.h"

// The views of the file select screens and their child views: fileSelUIView (the three files), modeSelUIView (start,
// copy, remove), playStyleSelUIView (single player or wireless) and groupCreateUIView (host or join a wireless group).

#define CTRL (&fileSelCtrl)

// The texts of the three file slots: their places (text id, 11, cell buffer, character offset, x, y, width, height,
// palette and the pixel offset) and the scene
static Knife::Message::RenderTargetDesc viewTextTargets[] = {
    {9000, 11, NULL, 800, 8, 4, 11, 2, 15, 0, 3},
    {9001, 11, NULL, 828, 8, 10, 11, 2, 15, 0, 3},
    {9002, 11, NULL, 856, 8, 16, 11, 2, 15, 0, 3},
};
static Knife::Message::TextRenderSceneInfo viewTextSceneInfo = {
    0x400,                    // text pool
    {1, 1, 1, 1, 1, 1, 1, 1}, // palettes of the BG and OBJ texts, main and sub screen
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {NULL}, {NULL}, NULL, NULL, // screen and OAM buffers
    {0}, 0, 0, {0}, 0, 0,       // no pictograms
    {0}, 0, 0,
    3, viewTextTargets,
};

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

// Placement form of operator new: returns the given address, to construct a view in static storage.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// Constructs the local static child views once, links them to the view and requests the file select music
void fileSelUIView::vfunc0(void) {
    if ((uiViewGuards.fileSelectChild & 1) == 0) {
        ::new (&fileSelNameEntryView) nameEntryUIView;
        uiViewGuards.fileSelectChild |= 1;
    }
    if ((uiViewGuards.fileSelectRoot & 1) == 0) {
        ::new (&uiViewGuards.fileSelectBase) emptyUIView;
        uiViewGuards.fileSelectRoot |= 1;
    }
    if ((uiViewGuards.fileSelectMode & 1) == 0) {
        ::new (&fileSelModeSelView) modeSelUIView;
        uiViewGuards.fileSelectMode |= 1;
    }
    basedUIView::vfunc0();
    baseView = &uiViewGuards.fileSelectBase;
    modeSelView = &fileSelModeSelView;
    nameEntryView = &fileSelNameEntryView;
    viewId = 0;
    baseView->vfunc0();
    modeSelView->vfunc0();
    nameEntryView->vfunc0();
    cursor = multiSioSelect.index;
    state = 0;
    savedStateCount = 0;
    needsRedraw = 0;
    SoundReq(0x193);
    fsLoadFiles();
    basedUIView_setRootView(this, baseView);
}

// fileSelUIView::viewWillApper() (0x020a761c): with the lobby flag set, the first child enters; otherwise the saved
// entry is taken from the list, sent, and the top view enters
void fileSelUIView::enter(void) {
    NNSG2dCharacterData *sendEntry;

    if (screenFlags.lobbyResult != 0) {
        modeSelView->enter();
        return;
    }
    s32 empty = (savedStateCount == 0);

    if (empty) {
        state = 0;
    } else {
        savedStateCount--;
        state = (u8)savedStates[savedStateCount];
        sendEntry = screenResources.bg[1].info.charChunk;
        subTaskSendBgChar(1, sendEntry->pRawData, 0, sendEntry->szByte);
    }
    needsRedraw = 1;
    fileSelUIView_setupTextRender(this);
    viewStack[stackIndex]->enter();
}

// fileSelUIView::checkSaveStatus() (0x020a76d0): looks at the state of the three save entries; the states 3 and 4 start
// a task chain, 6 and 7 pick a result, and a result shows the status through subtask_dialogCreate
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
void fileSelUIView_setupTextRender(fileSelUIView *self) {
    s32 width;
    s32 half;
    u32 i;
    Knife::Message::RenderTargetDesc *target;
    s32 column;
    u8 **cellBufferRef;

    Knife_Message_CleanupTextRenderer();
    width = knife_GetFontStrWidth_04c2e0(0x84f, 0, &KnifeApp_getInstance()->screenTokenizer);
    half = (0x100 - width) / 2;
    column = half / 8;
    cellBufferRef = &fileSelCtrl.bgCharBuffer;
    for (i = 0; i < 3; i++) {
        target = &viewTextTargets[i];
        if (fsFileCheck(i)) {
            target->textId = 0x2328 + i;
            target->cellX = 8;
            target->posX = 0;
            target->cellY = i * 6 + 4;
            target->posY = 3;
            target->widthCells = 0xb;
        } else {
            target->textId = 0x84f;
            target->cellX = column;
            target->posX = half % 8;
            target->cellY = i * 6 + 5;
            target->posY = 2;
            target->widthCells = 0xe;
        }
        target->area = *cellBufferRef + target->charOffset * 0x20;
    }
    viewTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&viewTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      self);
    DC_FlushRange(*cellBufferRef + 0x6400, 0xa80);
    subTaskSendBgChar(1, *cellBufferRef + 0x6400, 0x6400, 0xa80);
}

// fileSelUIView::viewDidDisapper() (0x020a78f4): calls the virtual slot 4 of the focused object, then cleans up the
// text renderer
void fileSelUIView::leave(void) {
    viewStack[stackIndex]->leave();
    Knife_Message_CleanupTextRenderer();
}

static inline void SetPosNow(UIObject *o, s32 x, s32 y) {
    o->durationFP = 0;
    o->pos.x = x;
    o->pos.y = y;
}

// fileSelUIView::resetFileTagPos(long, long) (0x020a7918): puts the two tag objects of each slot at the slot's position
// moved by (x, y), in 16.12 fixed point, and stops their moves
void fileSelUIView_resetFileTagPos(fileSelUIView *self, s32 x, s32 y) {
    RowObjects3 rows = fileSelResetRowIds;
    u32 i;

    for (i = 0; i < 3; i++) {
        SetPosNow(fileSelCtrl.getObject(rows.id[i][0]), (x + fileSelRowPos[i].x) << 12, (y + fileSelRowPos[i].y) << 12);
        SetPosNow(fileSelCtrl.getObject(rows.id[i][1]), (x + fileSelRowPos[i].x) << 12, (y + fileSelRowPos[i].y) << 12);
    }
}

// fileSelUIView::move (0x020a7a60) and its wrappers for the move kinds 0 to 3 (0x020a8138 to 0x020a8168).

// Puts an object at a pixel position and stops its move
static inline void UIObject_setPos(UIObject *obj, s32 x, s32 y) {
    obj->durationFP = 0;
    obj->pos.x = x << 12;
    obj->pos.y = y << 12;
}

// fileSelUIView::resetLinkPos (0x020a79d8): puts the first three label objects at their target positions, moved by (x,
// y)
void fileSelUIView_resetLinkPos(fileSelUIView *self, s32 x, s32 y) {
    UIObject_setPos(&CTRL->uiObjects[0], fileSelLabelPos[0].x + x, fileSelLabelPos[0].y + y);
    UIObject_setPos(&CTRL->uiObjects[1], fileSelLabelPos[1].x + x, fileSelLabelPos[1].y + y);
    UIObject_setPos(&CTRL->uiObjects[2], fileSelLabelPos[2].x + x, fileSelLabelPos[2].y + y);
}

// fileSelUIView::move(long) (0x020a7a60): slides the file select objects. 0 moves everything in (the title objects
// from the left, the file rows from the right), 1 moves them in again after the selected file (offset by the slot),
// 2 and 3 move them out (the file rows towards the left, respectively towards the right). The view itself is not used.
// The loop counters are separate variables: one shared counter gives other registers in case 1.
void fileSelUIView_move(void *self, s32 mode) {
    s32 frames;
    s32 slotOffset;
    s32 x;
    RowObjects3 rows = fileSelMoveRowIds;

    switch (mode) {
    case 0:
        CTRL->uiObjects[FILESEL_OBJ_TOP_PANEL].visible = 1;
        CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].visible = 1;
        UIObject_setPos(&CTRL->uiObjects[54], fileSelTitlePos.x, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_TITLE_A], fileSelTitlePos.x - 0x100, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_TITLE_B], fileSelTitlePos.x - 0x100, fileSelTitlePos.y);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0], sListPanelPos[1] + sListPanelHiddenY);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames,
                         ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewMoveFrames,
                         ANIMATION_CURVE_EASE_OUT);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = fileSelCtrl.getObject(i);
            UIObject *rowObj = fileSelCtrl.getObject(rows.id[i][0]);
            UIObject *nameObj = fileSelCtrl.getObject(rows.id[i][1]);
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
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0], sListPanelPos[1] + sListPanelHiddenY);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_TITLE_A], fileSelTitlePos.x + 0x100, fileSelTitlePos.y + slotOffset);
        UIObject_setPos(&CTRL->uiObjects[FILESEL_OBJ_TITLE_B], fileSelTitlePos.x + 0x100, fileSelTitlePos.y + slotOffset);
        frames = sViewMoveFrames;
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], fileSelTitlePos.x << 12, (fileSelTitlePos.y + slotOffset) << 12, frames,
                         ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], fileSelTitlePos.x << 12, (fileSelTitlePos.y + slotOffset) << 12, frames,
                         ANIMATION_CURVE_EASE_OUT);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = fileSelCtrl.getObject(i);
            UIObject_setPos(labelObj, fileSelLabelPos[i].x - 0x100, fileSelLabelPos[i].y - slotOffset);
            UIObject *rowObj = fileSelCtrl.getObject(rows.id[i][0]);
            UIObject_setPos(rowObj, fileSelRowPos[i].x - 0x100, fileSelRowPos[i].y - slotOffset);
            UIObject *nameObj = fileSelCtrl.getObject(rows.id[i][1]);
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
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], x, CTRL->uiObjects[FILESEL_OBJ_TITLE_A].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], x, CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = fileSelCtrl.getObject(i);
            UIObject_movePos(labelObj, (fileSelLabelPos[i].x - 0x100) << 12, labelObj->pos.y, frames,
                             ANIMATION_CURVE_EASE_IN);
            UIObject *rowObj = fileSelCtrl.getObject(rows.id[i][0]);
            x = (fileSelRowPos[i].x - 0x100) << 12;
            UIObject_movePos(rowObj, x, rowObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
            UIObject *const nameObj = fileSelCtrl.getObject(rows.id[i][1]);
            UIObject_movePos(nameObj, x, nameObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    case 3:
        frames = sViewMoveFrames;
        x = (fileSelTitlePos.x - 0x100) << 12;
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], x, CTRL->uiObjects[FILESEL_OBJ_TITLE_A].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], x, CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.y, frames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12,
                         sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12,
                         sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        for (u32 i = 0; i < 3; i++) {
            UIObject *labelObj = fileSelCtrl.getObject(i);
            UIObject_movePos(labelObj, (fileSelLabelPos[i].x + 0x100) << 12, labelObj->pos.y, frames,
                             ANIMATION_CURVE_EASE_IN);
            UIObject *rowObj = fileSelCtrl.getObject(rows.id[i][0]);
            x = (fileSelRowPos[i].x + 0x100) << 12;
            UIObject_movePos(rowObj, x, rowObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
            UIObject *nameObj = fileSelCtrl.getObject(rows.id[i][1]);
            UIObject_movePos(nameObj, x, nameObj->pos.y, frames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    }
}

// Slides the file select objects in (move 0).
void fileSelUIView_moveIn(void *self) {
    fileSelUIView_move(self, 0);
}

// Slides the file select objects in again when coming back from the next view, around the selected file (move 1).
void fileSelUIView_moveInReturn(void *self) {
    fileSelUIView_move(self, 1);
}

// Slides the file select objects out when the next view opens: titles to the right, file rows to the left (move 2).
extern "C" void fileSelUIView_moveOut(void *self) {
    fileSelUIView_move(self, 2);
}

// Slides the file select objects out: titles to the left, file rows to the right, panels down (move 3).
void fileSelUIView_moveOutReturn(void *self) {
    fileSelUIView_move(self, 3);
}

// fileSelUIView::moveOut_wait() (0x020a8178): true once the first UI object has finished its move (ratio 0x1000)
BOOL fileSelUIView_moveOut_wait(void *self) {
    return UIObject_getDurationRatio(fileSelCtrl.uiObjects) == 0x1000;
}

// fileSelUIView::update() (0x020a8198): the file select screen: 0 and 1 move the objects in, 5
// waits for the move and moves the list panel, 6 checks the save status, 10 lets the player choose a file (the
// cursor is the selected row), 0xf and 0x10 wait for the move out, 0x1e and 0x1f show the error of a broken file.
void fileSelUIView::vfunc1(void) {
    u32 i;
    s32 row;
    s32 slotOffset;
    s32 y;
    s32 x;
    s32 ty;
    s32 tx;
    s32 frames;
    volatile u32 *dispcnt;
    RowObjects3 rows = fileSelUpdateRowIds;
    UIObject *obj;
    s8 oldCursor;
    s32 curve;

    viewStack[stackIndex]->vfunc1();
    switch (state) {
    case 0:
        fileSelUIView_moveIn(this);
        state = 5;
        knife_title_dialogDisp(0x834);
        break;
    case 1:
        fileSelUIView_moveInReturn(this);
        state = 5;
        if (viewStack[stackIndex]->viewId != 1) {
            knife_title_dialogDisp(0x834);
        }
        break;
    case 5:
        dispcnt = (volatile u32 *)0x04001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1f00;
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A]) == 0x1000) {
            UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            state = 6;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL]) == 0x1000) {
            state = 10;
            if (fileSelUIView_checkSaveStatus(this) != 0) {
                state = 0x1e;
                timer = 0xb4;
            }
        }
        break;
    case 10:
        if (viewStack[stackIndex]->viewId != 1) {
            oldCursor = cursor;
            switch (keysPressed) {
            case 0x80:
                needsRedraw = 1;
                cursor = oldCursor + 1;
                break;
            case 0x40:
                needsRedraw = 1;
                cursor = oldCursor - 1;
                break;
            case 2:
                fileSelUIView_moveOutReturn(this);
                SoundReq(0x44);
                state = 0xf;
                break;
            case 1:
                SoundReq(0x3e);
                fileSelCtrl.selectedSlot = cursor;
                multiSioSelect.index = cursor;
                if (fsFileCheck(cursor) != 0) {
                    slotOffset = cursor * 0x30;
                    frames = sViewMoveFrames;
                    i = 0;
                    needsRedraw = 1;
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], 0, slotOffset << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_CURSOR], fileSelCursorPos[cursor].x << 12,
                                     (fileSelCursorPos[cursor].y - slotOffset) << 12, frames, ANIMATION_CURVE_EASE_OUT);
                    for (i = 0; i < 3; i++) {
                        UIObject_movePos(fileSelCtrl.getObject(i), fileSelLabelPos[i].x << 12, (fileSelLabelPos[i].y - slotOffset) << 12, frames,
                                         ANIMATION_CURVE_EASE_OUT);
                        ty = (fileSelRowPos[i].y - slotOffset) << 12;
                        tx = fileSelRowPos[i].x << 12;
                        UIObject_movePos(fileSelCtrl.getObject(rows.id[i][0]), tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                        UIObject_movePos(fileSelCtrl.getObject(rows.id[i][1]), tx, ty, frames, ANIMATION_CURVE_EASE_OUT);
                    }
                    for (i = 0; i < 3; i++) {
                        if (i != cursor) {
                            fileSelCtrl.getObject(i)->setVisible(0);
                            fileSelCtrl.getObject(rows.id[i][0])->setVisible(0);
                            fileSelCtrl.getObject(rows.id[i][1])->setVisible(0);
                        }
                    }
                    basedUIView_push_view(this, modeSelView);
                } else {
                    state = 0x10;
                    fileSelUIView_moveOut(this);
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                                     ANIMATION_CURVE_EASE_IN);
                }
                break;
            }
            clamp_s8(cursor, 0, 2);
            if (oldCursor != cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = fileSelCursorPos[cursor].x << 12;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = fileSelCursorPos[cursor].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 0xf:
        if (fileSelUIView_moveOut_wait(this)) {
            screenFlags.lobbyResult = 1;
            screenFlags.lobbyNextScreen = 1;
            fileSelCtrl.pendingFlag = 0x83;
            knife_title_dialogDelete();
        }
        break;
    case 0x10:
        if (fileSelUIView_moveOut_wait(this)) {
            savedStates[savedStateCount++] = 1;
            basedUIView_push_view(&fileSelCtrl, nameEntryView);
        }
        break;
    case 0x1e:
        CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].durationFP = 0;
        CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].pos.x = uiWaitDialog_position[0] << 12;
        CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].pos.y = uiWaitDialog_position[1] << 12;
        if (timer == 0) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed & 1) {
                subtask_dialogDelete();
                subtask_dialogCreate(0xf, 0, 0, 0);
                timer = 0x3c;
                state = 0x1f;
            }
        } else {
            timer--;
        }
        break;
    case 0x1f:
        if (timer == 0xf) {
            fileSelUIView_errorFileInit(this);
        }
        if (timer != 0) {
            timer--;
        } else {
            state = 6;
            subtask_dialogDelete();
        }
        break;
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 4);
    if (isListHidden != 0) {
        return;
    }
    fileSelUIView_updateFileselScreen(this);
    for (row = 0; row < 3; row++) {
        if (cursor == row) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[row][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[row][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

extern "C" void clearSaveData(u8 index);
void Knife_InitialSaveFile(u8 index);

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

// fileSelUIView_updateFileselScreen(fileSelUIView *) (0x020a8904, size 0x474): redraws the file select screen: the
// cursor entries, the frames and values of the three files, the palette of the selected row, then sends both screens
// and the text characters to VRAM.
void fileSelUIView_updateFileselScreen(fileSelUIView *self) {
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
            viewTextTargets[slot].textId = slot + 0x2328;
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
        if (self->cursor == slot) {
            set_bg_pal_xywh(buffer, 2, top, 0x1c, 4, 4);
        } else if (self->viewStack[self->stackIndex]->viewId == 1) {
            set_bg_NULL_xywh(buffer, 2, slot * 6 + 4, 0x1c, 4);
            set_bg_NULL_xywh(screenResources.work->bgBuffer, 2, slot * 6 + 4, 0x1c, 4);
        } else {
            set_bg_pal_xywh(buffer, 2, top, 0x1c, 4, 3);
        }
        if (self->cursor == slot || self->viewStack[self->stackIndex]->viewId != 1) {
            subtask_redraw_text(slot);
        }
    }
    DC_FlushRange(screenResources.work->bgBuffer, 0x600);
    DC_FlushRange(buffer, 0x600);
    subTaskSendScr(1, screenResources.work->bgBuffer, 0, 0x600);
    subTaskSendScr(2, buffer, 0, 0x600);
    DC_FlushRange(fileSelCtrl.bgCharBuffer + 0x6400, 0xa80);
    subTaskSendBgChar(1, fileSelCtrl.bgCharBuffer + 0x6400, 0x6400, 0xa80);
}

// fileSelUIView::getText(Knife::Message::Text*, unsigned long, Knife::Message::Language) (0x020a8d78): fills the text
// record for the save entry textId (entries of 0x50 bytes from 9000)
bool fileSelUIView::getText(Knife::Message::Text *text, u32 textId, Knife::Message::Language language) {
    text->ces = (Knife::Message::ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
    text->data = saveSlots[textId - 9000].str08;
    text->size = 0x10;
    return true;
}

// Writes the three child views and the state of the view to the buffer and advances the buffer pointer.
void fileSelUIView::serialize(u8 **buf) {
    baseView->serialize(buf);
    modeSelView->serialize(buf);
    nameEntryView->serialize(buf);

    MI_CpuCopy(&cursor, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&state, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&isListHidden, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&needsRedraw, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&savedStateCount, *buf, 4);
    *buf += 4;
    MI_CpuCopy(savedStates, *buf, 0x20);
    *buf += 0x20;
}

// Reads back what serialize wrote and advances the buffer pointer.
void fileSelUIView::deserialize(u8 **buf) {
    baseView->deserialize(buf);
    modeSelView->deserialize(buf);
    nameEntryView->deserialize(buf);

    MI_CpuCopy(*buf, &cursor, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &state, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &isListHidden, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &needsRedraw, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &savedStateCount, 4);
    *buf += 4;
    MI_CpuCopy(*buf, savedStates, 0x20);
    *buf += 0x20;
}

// fileSelUIView slot 2 (0x020a8f7c): empty
void fileSelUIView::vfunc2(void) {
}

// modeSelUIView: the mode select view of a save file (start, copy and remove).

// Constructs the play style child view once and initialises the base view, the cursor, the state and the child.
void modeSelUIView::vfunc0(void) {
    if ((uiViewGuards.modeSelectPlayStyle & 1) == 0) {
        ::new (&modeSelPlayStyleView) playStyleSelUIView;
        uiViewGuards.modeSelectPlayStyle |= 1;
    }

    basedUIView::vfunc0();
    child = &modeSelPlayStyleView;
    cursor = 0;
    state = 0;
    needsRedraw = 0;
    viewId = 1;
    child->vfunc0();
    savedPosYCount = 0;
}

// modeSelUIView::viewWillApper() (0x020a8ff0): pushes the child view when the lobby flag is set, otherwise resets the
// cursor and shows the mode select message
void modeSelUIView::enter(void) {
    if (screenFlags.lobbyResult != 0) {
        basedUIView_push_view(&fileSelCtrl, child);
    } else {
        state = 1;
        step = 0;
        cursor = 0;
        pendingMessageId = 0;
        knife_title_dialogDisp(0x835);
    }
}

// modeSelUIView::leave() (0x020a9048): the default leave, which only removes the title dialog
void modeSelUIView::leave(void) {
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
    modeSelUIView *self = (modeSelUIView *)selfPtr;
    RowObjects3 buttons = modeSelLeaveButtonIds;
    RowObjects3 rows = modeSelLeaveRowIds;
    fileSelUIViewCtrl *ctrl;
    u32 i;
    s32 j;

    switch (self->step) {
    case 0:
        modeSelUIView_moveOut(self);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_A], fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TITLE_B], fileSelTitlePos.x << 12, fileSelTitlePos.y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        for (i = 0; i < 3; i++) {
            UIObject_movePos(fileSelCtrl.getObject(i), fileSelLabelPos[i].x << 12, fileSelLabelPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(fileSelCtrl.getObject(rows.id[i][0]), fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(fileSelCtrl.getObject(rows.id[i][1]), fileSelRowPos[i].x << 12, fileSelRowPos[i].y << 12, sViewLeaveFrames, ANIMATION_CURVE_EASE_IN);
        }
        self->step++;
        break;
    case 1:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_MODE_BUTTON]) == 0x1000) {
            for (i = 0; i < 3; i++) {
                fileSelCtrl.getObject(i)->setVisible(1);
                fileSelCtrl.getObject(rows.id[i][0])->setVisible(1);
                fileSelCtrl.getObject(rows.id[i][1])->setVisible(1);
            }
            ((fileSelUIView *)self->parent)->needsRedraw = 1;
            basedUIView_pop_view(self->parent);
            knife_title_dialogDisp(0x834);
        }
        break;
    }
    ctrl = &fileSelCtrl;
    for (j = 0; j < 3; j++) {
        if (self->cursor == j) {
            fileSelUIViewCtrl_addOamEntry_0ad964(ctrl, buttons.id[j][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(ctrl, buttons.id[j][1]);
        }
    }
    return 0;
}

// Slides the three mode buttons and their labels in from below (step 0) or out again (step 1).
void modeSelUIView_move(modeSelUIView *self, s32 step) {
    RowObjects3 buttons = modeSelMoveButtonIds;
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
            b = &fileSelCtrl.uiObjects[buttons.id[i][1]];
            a = &fileSelCtrl.uiObjects[buttons.id[i][0]];
            a->visible = 1;
            b->visible = 1;
            a->durationFP = zero;
            y = modeSelButtonPos[i].y;
            x = modeSelButtonPos[i].x << 12;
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
            y = (modeSelButtonPos[k].y + 0x90) << 12;
            b = fileSelCtrl.getObject(buttons.id[k][1]);
            a = fileSelCtrl.getObject(buttons.id[k][0]);
            x = modeSelButtonPos[k].x << 12;
            UIObject_movePos(a, x, y, duration, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(b, x, y, duration, ANIMATION_CURVE_EASE_IN);
        }
    }
    }
}

// Slides the three mode buttons up into place from below (move 0).
void modeSelUIView_moveIn(void *self) {
    modeSelUIView_move((modeSelUIView *)self, 0);
}

// Slides the three mode buttons down and out (move 1).
void modeSelUIView_moveOut(void *self) {
    modeSelUIView_move((modeSelUIView *)self, 1);
}

static inline UIObject *getCtrlObject(fileSelUIViewCtrl *ctrl, s32 index) {
    return &ctrl->uiObjects[index];
}

static inline void setObjectVisible(UIObject *object, u8 visible) {
    object->visible = visible;
}

// modeSelUIView::updateMain() (0x020a94b4): the three items of the mode select screen (step is the state, cursor the
// item under the cursor)
s32 modeSelUIView_updateMain(void *arg) {
    modeSelUIView *self = (modeSelUIView *)arg;
    RowObjects3 buttons = modeSelMainButtonIds;
    RowObjects3 rows = modeSelMainRowIds;
    ModeSelNeighbors neighbors = modeSel_neighborTable;
    s32 result = 0;
    s32 i;
    u32 j;
    s32 next;
    s32 dur;

    switch (self->step) {
    case 0:
        for (j = 0; j < 3; j++) {
            if (j == fileSelCtrl.selectedSlot) {
                setObjectVisible(getCtrlObject(CTRL, rows.id[j][0]), 1);
                setObjectVisible(getCtrlObject(CTRL, rows.id[j][1]), 1);
                setObjectVisible(getCtrlObject(CTRL, (u8)j), 1);
            } else {
                setObjectVisible(getCtrlObject(CTRL, rows.id[j][0]), 0);
                setObjectVisible(getCtrlObject(CTRL, rows.id[j][1]), 0);
                setObjectVisible(getCtrlObject(CTRL, (u8)j), 0);
            }
        }
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_MODE_BUTTON]) != 0x1000) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, buttons.id[0][1]);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, buttons.id[1][1]);
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, buttons.id[2][1]);
            return 0;
        }
        switch (keysPressed) {
        case 0x40:
            next = neighbors.next[self->cursor * 4];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 0x80:
            next = neighbors.next[self->cursor * 4 + 1];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 0x20:
            next = neighbors.next[self->cursor * 4 + 2];
            if (next != -1) {
                self->cursor = next;
                SoundReq(0x3d);
            }
            break;
        case 0x10:
            next = neighbors.next[self->cursor * 4 + 3];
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
            if (self->cursor == 0) {
                modeSelUIView_moveOut(self);
                dur = sPanelLeaveFrames;
                UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                fileSelUIView_moveOut(self->parent);
                {
                    fileSelUIView *parent = (fileSelUIView *)self->parent;
                    u32 *list = &parent->savedStateCount;
                    u32 pos = list[0];
                    u32 *slot = list + 1 + pos;
                    list[0] = pos + 1;
                    *slot = 1;
                }
                self->step = 0x19;
            } else if (self->cursor == 1) {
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
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    self->step = 0x14;
                    break;
                }
            } else if (self->cursor == 2) {
                if (fsFileCount() != 0) {
                    modeSelUIView_moveOut(self);
                    dur = sPanelLeaveFrames;
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_TOP_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, dur, ANIMATION_CURVE_EASE_IN);
                    self->step = 0xa;
                } else {
                    subtask_dialogCreate(2, 0, 0, 0);
                }
            }
            break;
        }
        clamp_s8(self->cursor, 0, 2);
        CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
        CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = modeSel_cursorPosTable[self->cursor].x << 12;
        CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = modeSel_cursorPosTable[self->cursor].y << 12;
        fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        break;
    case 5:
        CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].visible = 0;
        if (keysPressed == 1) {
            CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].visible = 1;
            subtask_dialogDelete();
            self->step = 0;
        }
        break;
    case 10:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_MODE_BUTTON]) == 0x1000) {
            result = 5;
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_MODE_BUTTON]) == 0x1000) {
            result = 4;
        }
        break;
    case 0x19:
        if (fileSelUIView_moveOut_wait(self->parent)) {
            basedUIView_push_view(CTRL, self->child);
        }
        break;
    }
    for (i = 0; i < 3; i++) {
        if (self->cursor == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, buttons.id[i][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, buttons.id[i][1]);
        }
    }
    return result;
}

// modeSelUIView::updateCopyFileselScreen() (0x020a9aa0): when the screen is marked dirty, redraws the two BG screens of
// the copy target list (one 10 column name field and 3 cell icon per file, the chosen row in another palette, unused
// rows cleared) and sends them
void modeSelUIView_updateCopyFileselScreen(modeSelUIView *self) {
    u8 *buffer;
    u32 slot;
    u32 count;
    u32 column;
    s32 drawn;
    ModeSelWork **work = (ModeSelWork **)&subTaskWork;
    ScreenResources *resources;

    if (self->needsRedraw == 0) {
        return;
    }
    self->needsRedraw = 0;
    resources = &screenResources;
    MIi_CpuCopyFast(resources->bg[1].info.scrChunk->rawData, (u8 *)fileSelCtrl.bg1ScreenBuffer, 0x600);
    MIi_CpuCopyFast(resources->bg[2].info.scrChunk->rawData, (u8 *)fileSelCtrl.bg2ScreenBuffer, 0x600);
    (*work)->bgBuffer = (u8 *)fileSelCtrl.bg1ScreenBuffer;
    buffer = (u8 *)fileSelCtrl.bg2ScreenBuffer;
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
void modeSelUIView_setupTextRender(modeSelUIView *self) {
    u32 i;
    s32 width;
    s32 half;
    Knife::Message::RenderTargetDesc *target;
    u8 **cellBufferRef;

    Knife_Message_CleanupTextRenderer();
    width = knife_GetFontStrWidth_04c2e0(0x84f, 0, &KnifeApp_getInstance()->screenTokenizer);
    half = (0x100 - width) / 2;
    cellBufferRef = &fileSelCtrl.bgCharBuffer;
    for (i = 0; i < 2; i++) {
        target = &viewTextTargets[i];
        target->textId = 0x84f;
        target->cellX = half / 8;
        target->posX = half % 8;
        target->cellY = i * 6 + 5;
        target->posY = 2;
        target->widthCells = 0xe;
        target->area = *cellBufferRef + target->charOffset * 0x20;
    }
    viewTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&viewTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      (fileSelUIView *)self->parent);
    DC_FlushRange(*cellBufferRef + 0x6400, 0xa80);
    subTaskSendBgChar(1, *cellBufferRef + 0x6400, 0x6400, 0xa80);
}

static inline void setPosNow(UIObject *obj, s32 x, s32 y) {
    obj->durationFP = 0;
    obj->pos.x = x;
    obj->pos.y = y;
}

static inline void setPosPoint(UIObject *obj, const UIPos2 *point) {
    obj->durationFP = 0;
    obj->pos.x = point->x << 12;
    obj->pos.y = point->y << 12;
}

static inline void setRowVisible(u8 index, u8 visible) {
    fileSelCtrl.getObject(index)->setVisible(visible);
}

static inline void pushPosY(modeSelUIView *self, s32 y) {
    self->savedPosY[self->savedPosYCount++] = y;
}

// The copy screen of the file select. State 0 opens the list of free target files, 5 moves the cursor and starts or
// cancels the copy, 10 copies and returns to the file view, 0xf waits for the closing animation. Returns the next view
// state.
s32 modeSelUIView_updateCopy(void *selfPtr) {
    modeSelUIView *self = (modeSelUIView *)selfPtr;
    RowObjects3 rows = modeSelCopyRowIds;
    s8 oldChoice = self->cursor;
    s32 i;
    s32 count;

    switch (self->step) {
    case 0:
        ((fileSelUIView *)self->parent)->isListHidden = 1;
        pushPosY(self, CTRL->uiObjects[FILESEL_OBJ_TITLE_A].pos.y);
        pushPosY(self, CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.y);
        CTRL->uiObjects[FILESEL_OBJ_COPY_PANEL].visible = 1;
        setPosPoint(&CTRL->uiObjects[FILESEL_OBJ_TITLE_A], &fileSelTitlePos);
        setPosPoint(&CTRL->uiObjects[FILESEL_OBJ_TITLE_B], &fileSelTitlePos);
        setPosNow(&CTRL->uiObjects[FILESEL_OBJ_COPY_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_COPY_PANEL], sTopPanelPos[0] << 12, sTopPanelPos[1] << 12,
                         sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12,
                         sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        self->cursor = 0;
        self->fileCount = 3 - fsFileCount();
        for (i = 0, count = 0; i < 3; i++) {
            if (fsFileCheck((u8)i) == 0) {
                self->fileSlots[count] = i;
                setPosNow(fileSelCtrl.getObject(rows.id[i][0]), fileSelRowPos[count].x << 12, fileSelRowPos[count].y << 12);
                setPosNow(fileSelCtrl.getObject(rows.id[i][1]), fileSelRowPos[count].x << 12, fileSelRowPos[count].y << 12);
                fileSelCtrl.getObject(rows.id[i][0])->setVisible(1);
                fileSelCtrl.getObject(rows.id[i][1])->setVisible(1);
                count++;
            }
        }
        self->step = 5;
        knife_title_dialogDisp(0x836);
        modeSelUIView_setupTextRender(self);
        self->needsRedraw = 1;
        break;
    case 5:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_COPY_PANEL]) == 0x1000) {
            switch (keysPressed) {
            case 0x40:
                self->cursor--;
                break;
            case 0x80:
                self->cursor++;
                break;
            case 2:
                SoundReq(0x44);
                UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_COPY_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12,
                                 sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12,
                                 sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.id[k][0], 0);
                    setRowVisible(rows.id[k][1], 0);
                }
                self->step = 0xf;
                break;
            case 1:
                self->step = 10;
                self->timer = 0x3c;
                subtask_dialogCreate(3, 0, 0, 0);
                *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
                CTRL->uiObjects[FILESEL_OBJ_COPY_PANEL].visible = 0;
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.id[k][0], 0);
                    setRowVisible(rows.id[k][1], 0);
                }
                break;
            }
            clamp_s8(self->cursor, 0, self->fileCount - 1);
            if (self->cursor != oldChoice) {
                self->needsRedraw = 1;
                SoundReq(0x3d);
            }
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = fileSelCursorPos[self->cursor].x << 12;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = fileSelCursorPos[self->cursor].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 10:
        CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].visible = 0;
        if (self->timer == 0x1e) {
            fsCopyFile(fileSelCtrl.selectedSlot, self->fileSlots[oldChoice]);
        }
        if (--self->timer == 0) {
            // drop the two saved positions
            self->savedPosYCount--;
            self->savedPosYCount--;
            CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].visible = 1;
            CTRL->uiObjects[FILESEL_OBJ_TITLE_A].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_TITLE_A].pos.x = fileSelTitlePos.x << 12;
            CTRL->uiObjects[FILESEL_OBJ_TITLE_A].pos.y = fileSelTitlePos.y << 12;
            CTRL->uiObjects[FILESEL_OBJ_TITLE_B].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.x = fileSelTitlePos.x << 12;
            CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.y = fileSelTitlePos.y << 12;
            fileSelUIView *parent = (fileSelUIView *)self->parent;
            basedUIView_pop_view(parent);
            parent->isListHidden = 0;
            parent->needsRedraw = 1;
            parent->cursor = 0;
            parent->enter();
            self->cursor = 0;
            subtask_dialogDelete();
            return 0;
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_COPY_PANEL]) == 0x1000) {
            UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12,
                             sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.y = self->savedPosY[--self->savedPosYCount];
            CTRL->uiObjects[FILESEL_OBJ_TITLE_A].pos.y = self->savedPosY[--self->savedPosYCount];
            s32 y = -CTRL->uiObjects[FILESEL_OBJ_TITLE_B].pos.y >> 12;
            ((fileSelUIView *)self->parent)->isListHidden = 0;
            fileSelUIView_resetFileTagPos((fileSelUIView *)self->parent, 0, y);
            fileSelUIView_resetLinkPos((fileSelUIView *)self->parent, 0, y);
            ((fileSelUIView *)self->parent)->needsRedraw = 1;
            fileSelUIView_setupTextRender((fileSelUIView *)self->parent);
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
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[slot][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[slot][1]);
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

static inline void finishRemove(modeSelUIView *self, s32 x, s32 y, s32 duration) {
    self->pendingMessageId = 0x835;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], x, y, duration, ANIMATION_CURVE_EASE_OUT);
}

// modeSelUIView::updateRemove() (0x020aa4ac): the confirmation screen for removing a file (step is the state,
// cursor the cursor on yes / no, timer a frame timer)
s32 modeSelUIView_updateRemove(void *selfPtr) {
    modeSelUIView *self = (modeSelUIView *)selfPtr;
    RowObjects2 choices = modeSelRemoveYesNoIds;
    RowObjects3 rows = modeSelRemoveRowIds;
    s32 next = 0;
    s8 oldCursor = self->cursor;
    u32 i;

    switch (self->step) {
    case 0:
        for (i = 0; i < 2; i++) {
            UIObject *obj = fileSelCtrl.getObject(choices.id[i][0]);
            obj->visible = 1;
            obj->durationFP = 0;
            obj->pos.x = modeSelRemoveYesNoPos[i].x << 12;
            obj->pos.y = (modeSelRemoveYesNoPos[i].y + 0x40) << 12;
            UIObject_movePos(obj, modeSelRemoveYesNoPos[i].x << 12, modeSelRemoveYesNoPos[i].y << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
            obj = fileSelCtrl.getObject(choices.id[i][1]);
            obj->visible = 1;
            obj->durationFP = 0;
            obj->pos.x = modeSelRemoveYesNoPos[i].x << 12;
            obj->pos.y = (modeSelRemoveYesNoPos[i].y + 0x40) << 12;
            UIObject_movePos(obj, modeSelRemoveYesNoPos[i].x << 12, modeSelRemoveYesNoPos[i].y << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        }
        showObject(&CTRL->uiObjects[FILESEL_OBJ_REMOVE_PANEL], sTopPanelPos[0], sTopPanelPos[1] + sTopPanelHiddenY);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_REMOVE_PANEL], sTopPanelPos[0] << 12, sTopPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        knife_title_dialogDisp(0x838);
        self->step = 5;
        self->cursor = 0;
        break;
    case 5:
        if (UIObject_getDurationRatio(fileSelCtrl.getObject(choices.id[0][0])) != 0x1000) {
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
                    setRowVisible(choices.id[j][0], 0);
                    setRowVisible(choices.id[j][1], 0);
                }
                for (s32 k = 0; k < 3; k++) {
                    setRowVisible(rows.id[k][0], 0);
                    setRowVisible(rows.id[k][1], 0);
                    setRowVisible(k, 0);
                }
                CTRL->uiObjects[FILESEL_OBJ_REMOVE_PANEL].visible = 0;
                CTRL->uiObjects[FILESEL_OBJ_LIST_PANEL].visible = 0;
            }
            break;
        }
        clamp_s8(self->cursor, 0, 1);
        if (oldCursor != self->cursor) {
            SoundReq(0x3d);
        }
        CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
        CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = modeSelRemoveCursorPos[self->cursor].x << 12;
        CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = modeSelRemoveCursorPos[self->cursor].y << 12;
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
            fileSelUIView *view = (fileSelUIView *)self->parent;

            basedUIView_pop_view(view);
            view->isListHidden = 0;
            view->needsRedraw = 1;
            view->cursor = 0;
            view->enter();
            self->cursor = 0;
        }
        break;
    case 0x14:
        for (u32 m = 0; m < 2; m++) {
            UIObject_movePos(fileSelCtrl.getObject(choices.id[m][0]), modeSelRemoveYesNoPos[m].x << 12, (modeSelRemoveYesNoPos[m].y + 0x40) << 12,
                             sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
            UIObject_movePos(fileSelCtrl.getObject(choices.id[m][1]), modeSelRemoveYesNoPos[m].x << 12, (modeSelRemoveYesNoPos[m].y + 0x40) << 12,
                             sPanelLeaveFrames, ANIMATION_CURVE_EASE_IN);
        }
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_REMOVE_PANEL], sTopPanelPos[0] << 12, (sTopPanelPos[1] + sTopPanelHiddenY) << 12, sPanelLeaveFrames,
                         ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, sPanelLeaveFrames,
                         ANIMATION_CURVE_EASE_IN);
        SoundReq(0x44);
        self->step = 0x19;
        break;
    case 0x19:
        if (UIObject_getDurationRatio(fileSelCtrl.getObject(choices.id[0][0])) == 0x1000) {
            next = 1;
            finishRemove(self, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sPanelMoveFrames);
        }
        break;
    }
    for (s32 n = 0; n < 2; n++) {
        if (self->cursor == n) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, choices.id[n][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, choices.id[n][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x1f);
    return next;
}

// modeSelUIView::update() (0x020aaaf8): runs the handler of the current state (1 to 5) and stores the state it returns;
// a pending dialog number in pendingMessageId is shown first
void modeSelUIView::vfunc1(void) {
    s32 next;

    switch (state) {
    case 1:
        next = modeSelUIView_updateApper(this);
        break;
    case 2:
        next = modeSelUIView_updateMain(this);
        break;
    case 3:
        next = modeSelUIView_updateDisapper(this);
        break;
    case 4:
        next = modeSelUIView_updateCopy(this);
        break;
    case 5:
        next = modeSelUIView_updateRemove(this);
        break;
    }
    if (pendingMessageId != 0) {
        knife_title_dialogDisp(pendingMessageId);
        pendingMessageId = 0;
    }
    if (next != 0) {
        step = 0;
        state = (u8)next;
    }
}

// modeSelUIView slot 2 (0x020aab7c): empty
void modeSelUIView::vfunc2(void) {
}

// playStyleSelUIView: the play style select view (single player or wireless).

// playStyleSelUIView initialize: constructs the two static child views once, initialises the base view and sets the
// root and second views
void playStyleSelUIView::vfunc0(void) {
    if ((uiViewGuards.playStyleRoot & 1) == 0) {
        ::new (&uiViewGuards.playStyleBase) emptyUIView;
        uiViewGuards.playStyleRoot |= 1;
    }
    if ((uiViewGuards.playStyleChild & 1) == 0) {
        ::new (&playStyleGroupCreateView) groupCreateUIView;
        uiViewGuards.playStyleChild |= 1;
    }
    basedUIView::vfunc0();
    viewId = 2;
    rootView = &uiViewGuards.playStyleBase;
    secondView = &playStyleGroupCreateView;
    rootView->vfunc0();
    secondView->vfunc0();
    basedUIView_setRootView(this, rootView);
    entryCount = 0;
    cursor = 0;
}

// playStyleSelUIView viewWillApper (0x020aac30): a pending selection with code 3 or 4 pushes the second view and
// returns; otherwise the pending flag clears, the saved entry is popped (or state cleared), and the title dialog is
// shown
void playStyleSelUIView::enter(void) {
    u8 *pending = &menuReturnFlag;
    s32 isEmpty;

    if (*pending != 0) {
        s8 codeSigned = (s8)((s8)screenFlags.lobbyNextScreen - 3);
        u8 code = (u8)codeSigned;

        if (code <= 1) {
            basedUIView_push_view(&fileSelCtrl, secondView);
            return;
        }
        *pending = 0;
    }
    isEmpty = (entryCount == 0);
    if (isEmpty) {
        state = 0;
    } else {
        state = 1;
        entryCount--;
        cursor = (u8)entries[entryCount];
    }
    if (OS_IsAvailableWireless() == 0) {
        cursor = 1;
        knife_title_dialogDisp(0x7ef);
        return;
    }
    knife_title_dialogDisp(0x83b);
}

// playStyleSelUIView leave (0x020aacfc): tail-calls knife_title_dialogDelete
void playStyleSelUIView::leave(void) {
    knife_title_dialogDelete();
}

// playStyleSelUIView::move(0): places the list objects right of the screen and slides them in (0x020aad08)
void playStyleSelUIView_move_in(playStyleSelUIView *self) {
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A].pos.x = (playStyleSel_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B].pos.x = (playStyleSel_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A].pos.x = (playStyleSel_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B].pos.x = (playStyleSel_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A], playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B], playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A], playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B], playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// playStyleSelUIView::move(1) (0x020aae54): slides the list objects out to the left
void playStyleSelUIView_move_out(playStyleSelUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A], (playStyleSel_slidePositionTable[0].x - 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B], (playStyleSel_slidePositionTable[0].x - 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A], (playStyleSel_slidePositionTable[1].x - 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B], (playStyleSel_slidePositionTable[1].x - 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

// playStyleSelUIView::move(2): places the list objects left of the screen and slides them in (0x020aaf4c)
void playStyleSelUIView_move_in_return(playStyleSelUIView *self) {
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A].pos.x = (playStyleSel_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B].pos.x = (playStyleSel_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A].pos.x = (playStyleSel_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B].pos.x = (playStyleSel_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A], playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B], playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A], playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B], playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// playStyleSelUIView::move(3) (0x020ab098): slides the list objects out to the right
void playStyleSelUIView_move_out_return(playStyleSelUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A], (playStyleSel_slidePositionTable[0].x + 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_B], (playStyleSel_slidePositionTable[0].x + 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_A], (playStyleSel_slidePositionTable[1].x + 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW1_B], (playStyleSel_slidePositionTable[1].x + 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

// playStyleSelUIView::update() (0x020ab190): state machine of the play style select screen:
// 0/1 slide in, 2 choose (single player / wireless), 3 pop the view, 4 wait for the wireless link and push the second
// view, 5 wait for the exchange request and start the save data exchange, 6 wait for its end, 7 countdown
void playStyleSelUIView::vfunc1(void) {
    RowObjects2 rows = playStyleSelRowIds;
    void *wirelessManager = Knife_Comm_WirelessManager_getInstance();
    s32 wirelessState = ((Knife::Comm::WirelessManager *)(wirelessManager))->getState();
    s32 i;
    s32 oldChoice;
    s32 slot;
    s32 sel;
    volatile u32 *dispcnt;

    switch (state) {
    case 0:
        playStyleSelUIView_clearScreen(this);
        playStyleSelUIView_move_in(this);
        state = 2;
        break;
    case 1:
        playStyleSelUIView_move_in_return(this);
        state = 2;
        break;
    case 2:
        dispcnt = (volatile u32 *)0x04001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1900;
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A]) == 0x1000) {
            oldChoice = cursor;
            switch (keysPressed) {
            case 0x80:
                cursor = oldChoice + 1;
                break;
            case 0x40:
                cursor = oldChoice - 1;
                break;
            case 2:
                state = 3;
                playStyleSelUIView_move_out_return(this);
                SoundReq(0x44);
                break;
            case 1:
                if (oldChoice == 0) {
                    if (wirelessState == 0) {
                        Knife_Comm_WirelessManager_turnOn(wirelessManager, 0);
                        state = 4;
                        sel = cursor;
                        sel = cursor;
                    slot = entryCount;
                        entryCount = slot + 1;
                        entries[slot] = sel;
                        playStyleSelUIView_move_out(this);
                        SoundReq(0x3e);
                    }
                } else if (oldChoice == 1) {
                    state = 5;
                    MachiukeStart();
                    sel = cursor;
                    slot = entryCount;
                    entryCount = slot + 1;
                    entries[slot] = sel;
                    playStyleSelUIView_move_out(this);
                    SoundReq(0x3e);
                }
                break;
            }
            if (OS_IsAvailableWireless() != 0) {
                clamp_s8(cursor, 0, 1);
            } else {
                clamp_s8(cursor, 1, 1);
            }
            if (oldChoice != cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = playStyleSel_cursorPosTable[cursor].x << 12;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = playStyleSel_cursorPosTable[cursor].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A]) == 0x1000) {
            basedUIView_pop_view(&fileSelCtrl);
        }
        break;
    case 4:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_PLAY_STYLE_ROW0_A]) == 0x1000 && wirelessState == 2) {
            basedUIView_push_view(&fileSelCtrl, secondView);
        }
        break;
    case 5:
        if (ComGetStatus() & 0x40) {
            gameState.playerCount = CountBits(ComGetStatus() & 0xf);
            exchange_savedata();
            state = 6;
        }
        break;
    case 6:
        if (is_exchange_savedata_end()) {
            ComFinishNoResult();
            timer = 1;
            state = 7;
        }
        break;
    case 7:
        if (--timer == 0) {
            fileSelCtrl.pendingFlag = 0x84;
        }
        break;
    }
    for (i = 0; i < 2; i++) {
        if (cursor == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[i][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[i][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

// Clears the text screen of the view and sends it to both screen layers.
void playStyleSelUIView_clearScreen(playStyleSelUIView *self) {
    FileSelectionTilemap *&bg1 = fileSelCtrl.bg1ScreenBuffer;
    MIi_CpuClear32(0, bg1, sizeof(FileSelectionTilemap));
    DC_FlushRange(bg1, sizeof(FileSelectionTilemap));
    subTaskSendScr(1, bg1, 0, sizeof(FileSelectionTilemap));
    subTaskSendScr(2, bg1, 0, sizeof(FileSelectionTilemap));
}

// playStyleSelUIView slot 2 (0x020ab520): empty
void playStyleSelUIView::vfunc2(void) {
}

// groupCreateUIView: the view of the player who creates a wireless group.

// groupCreateUIView::initialize (0x020ab524): constructs the two static child views once, initialises the base view and
// sets the root view
void groupCreateUIView::vfunc0(void) {
    if ((uiViewGuards.groupCreateChild & 1) == 0) {
        ::new (&groupCreateGroupSelView) groupSelectUIView;
        uiViewGuards.groupCreateChild |= 1;
    }
    if ((uiViewGuards.groupCreateRoot & 1) == 0) {
        ::new (&uiViewGuards.groupCreateBase) emptyUIView;
        uiViewGuards.groupCreateRoot |= 1;
    }
    basedUIView::vfunc0();
    rootView = &uiViewGuards.groupCreateBase;
    secondView = &groupCreateGroupSelView;
    rootView->vfunc0();
    secondView->vfunc0();
    viewId = 3;
    basedUIView_setRootView(this, rootView);
    cursor = 0;
    hasConnectError = 0;
    timer = 0;
    state = 0;
    entryCount = 0;
}

// Appearing: after a return from the game it pushes the second view again (next screen 4) or notes a connection error.
// Then it restores the saved entry, picks the first state (7 error, 1 returning, 0 new) and shows the title message.
void groupCreateUIView::enter(void) {
    s32 entry = 0;
    u8 *pending = &menuReturnFlag;
    if (*pending) {
        if ((s8)screenFlags.lobbyNextScreen == 4) {
            basedUIView_push_view(&fileSelCtrl, secondView);
            return;
        }
        s8 *state = &menuReturnError;
        if (*state == -1) {
            hasConnectError = 1;
            *state = 0;
        }
        *pending = 0;
        entry = 1;
    }
    s32 empty = entryCount == 0;
    if (!empty) {
        entryCount--;
        entry = entries[entryCount];
    }
    timer = 0;
    if (hasConnectError) state = 7;
    else if (entry) state = 1;
    else state = 0;
    knife_title_dialogDisp(0x83c);
}

// groupCreateUIView leave (0x020ab6cc): empty
void groupCreateUIView::leave(void) {
}

// groupCreateUIView::move(0): places the list objects right of the screen and slides them in (0x020ab6d0)
void groupCreateUIView_move_in(groupCreateUIView *self) {
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A].pos.x = (groupCreate_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B].pos.x = (groupCreate_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A].pos.x = (groupCreate_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B].pos.x = (groupCreate_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A], groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B], groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A], groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B], groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// groupCreateUIView::move(2): places the list objects left of the screen and slides them in (0x020ab81c)
void groupCreateUIView_move_in_return(groupCreateUIView *self) {
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A].pos.x = (groupCreate_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B].pos.x = (groupCreate_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B].pos.y = groupCreate_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A].pos.x = (groupCreate_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B].pos.x = (groupCreate_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B].pos.y = groupCreate_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].durationFP = 0;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A], groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B], groupCreate_slidePositionTable[0].x << 12, groupCreate_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A], groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B], groupCreate_slidePositionTable[1].x << 12, groupCreate_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// groupCreateUIView::move(3) (0x020ab968): slides the list objects out to the right
void groupCreateUIView_move_out_return(groupCreateUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A], (groupCreate_slidePositionTable[0].x + 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B], (groupCreate_slidePositionTable[0].x + 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A], (groupCreate_slidePositionTable[1].x + 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B], (groupCreate_slidePositionTable[1].x + 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

// groupCreateUIView::move(1) (0x020aba60): slides the list objects out to the left
void groupCreateUIView_move_out(groupCreateUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A], (groupCreate_slidePositionTable[0].x - 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_B], (groupCreate_slidePositionTable[0].x - 0x100) << 12, groupCreate_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_A], (groupCreate_slidePositionTable[1].x - 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW1_B], (groupCreate_slidePositionTable[1].x - 0x100) << 12, groupCreate_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelCtrl.uiObjects[FILESEL_OBJ_LIST_PANEL], sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

// groupCreateUIView::update (0x020abb58): the per-frame state machine of the group creation view
// (timer is the wait timer of the error dialog)
void groupCreateUIView::vfunc1(void) {
    RowObjects2 rows = groupCreateRowIds;
    void *manager;
    s32 wirelessState;
    s32 i;

    effectState.progress = opTitleState & 0xf;
    manager = Knife_Comm_WirelessManager_getInstance();
    wirelessState = ((Knife::Comm::WirelessManager *)manager)->getState();

    switch (state) {
    case 0:
        effectState.timer = 4;
        state = 2;
        groupCreateUIView_move_in(this);
        break;
    case 1:
        effectState.timer = 4;
        state = 2;
        groupCreateUIView_move_in_return(this);
        break;
    case 2:
        *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1900;
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A]) == 0x1000) {
            s8 oldCursor = cursor;

            switch (keysPressed) {
            case 0x40:
                cursor = oldCursor - 1;
                break;
            case 0x80:
                cursor = oldCursor + 1;
                break;
            case 2:
                if (wirelessState != 0) {
                    if (Knife_Comm_WirelessManager_turnOff(manager)) {
                        groupCreateUIView_move_out_return(this);
                        SoundReq(0x44);
                        state = 3;
                    }
                } else {
                    groupCreateUIView_move_out_return(this);
                    SoundReq(0x44);
                    state = 3;
                }
                break;
            case 1:
                if (oldCursor == 0) {
                    if (subtask_dialogWaitSend(this)) {
                        state = 4;
                    }
                } else {
                    groupCreateUIView_move_out(this);
                    state = 6;
                }
                SoundReq(0x3e);
                break;
            }
            clamp_s8(cursor, 0, 1);
            if (oldCursor != cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.x = groupCreate_cursorPosTable[cursor].x << 12;
            CTRL->uiObjects[FILESEL_OBJ_CURSOR].pos.y = groupCreate_cursorPosTable[cursor].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A]) == 0x1000) {
            if (wirelessState == 0) {
                basedUIView_pop_view(&fileSelCtrl);
            } else if (wirelessState != 3) {
                Knife_Comm_WirelessManager_turnOff(manager);
            }
        }
        break;
    case 4:
        if (wirelessState == 8) {
            MachiukeStart();
            effectState.frames = 0;
            groupCreateUIView_move_out(this);
            state = 5;
        }
        break;
    case 5:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A]) == 0x1000) {
            fileSelCtrl.pendingFlag = 0x84;
        }
        break;
    case 6:
        if (UIObject_getDurationRatio(&fileSelCtrl.uiObjects[FILESEL_OBJ_GROUP_CREATE_ROW0_A]) == 0x1000) {
            entries[entryCount++] = 1;
            basedUIView_push_view(&fileSelCtrl, secondView);
        }
        break;
    case 7:
        if (hasConnectError != 0) {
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
            hasConnectError = 0;
            return;
        }
        if (timer > 0x3c) {
            CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].durationFP = 0;
            CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].pos.x = uiWaitDialog_position[0] << 12;
            CTRL->uiObjects[FILESEL_OBJ_WAIT_DIALOG].pos.y = uiWaitDialog_position[1] << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x35);
            if (keysPressed == 1) {
                subtask_dialogDelete();
                state = 0;
                timer = 0;
                SoundReq(0x3e);
            }
            return;
        }
        timer++;
        return;
    }
    for (i = 0; i < 2; i++) {
        if (cursor == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[i][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, rows.id[i][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

// subtask_dialogWaitSend (0x020abf5c): status 0 starts the request and waits until the status reaches 2; status 2
// sends the entry (0x34 bytes at +8); anything else returns 0
BOOL subtask_dialogWaitSend(void *view) {
    void *obj;
    s32 status;
    u8 index;

    obj = Knife_Comm_WirelessManager_getInstance();
    KnifeApp_getInstance();
    status = ((Knife::Comm::WirelessManager *)(obj))->getState();
    if (status == 0) {
        Knife_Comm_WirelessManager_turnOn(obj, 0);
        while (status != 2) {
            OS_WaitVBlankIntr();
            Knife_Comm_WirelessManager_update(obj);
            status = ((Knife::Comm::WirelessManager *)(obj))->getState();
        }
    }
    if (status == 2) {
        index = fileSelCtrl.selectedSlot;
        if (((Knife::Comm::WirelessManager *)(obj))->startParent(4, 0x34, saveSlots[index].str08, 0xe) != 0) {
            return 1;
        }
        SoundReq(0x40);
        return 0;
    }
    return 0;
}

// groupCreateUIView slot 2 (0x020ac014): empty
void groupCreateUIView::vfunc2(void) {
}
