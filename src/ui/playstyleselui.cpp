// playStyleSelUIView: the play style select view (single player or wireless).

#include "ui/fileselui.h"
#include "engine/functions.h"
#include "global.h"
#include "ui/widget/baseduiview.h"
#include "ui/playstyleselui.h"
#include "ui/session_flags.h"
#include "ui/view_construction.h"
#include "engine/screen_globals.h"
#include "ui/playstyleselui_view.h"
#include "ui/playstyleselui_api.h"
#include "knife/message/playstyleselui_move.h"
#include "game/clamp_api.h"
#include "ui/exchange_savedata_api.h"
#include "knife/message/playstyle_update.h"
#include "knife/comm/wireless_manager.h"
#include "ui/shared_menu_state.h"
#include "knife/subtask/subtask.h"
#include "sdk/os/dc_cache.h"
#include "ui/file_selection_buffers.h"

// Recognize standard non-allocating placement construction in this fixed storage.
#pragma use_simple_stdpnew on

// Placement form of operator new: returns the given address, to construct a view in static storage.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// playStyleSelUIView initialize: constructs the two static child views once, initialises the base view and sets the
// root and second views
void playStyleSelUIView_initialize(PlayStyleSelUIView *self) {
    if ((uiViewGuards.playStyleRoot & 1) == 0) {
        ::new (&uiViewGuards.playStyleBase) basedUIView;
        uiViewGuards.playStyleRoot |= 1;
    }
    if ((uiViewGuards.playStyleChild & 1) == 0) {
        ::new (&playStyleGroupCreateView) groupCreateUIView;
        uiViewGuards.playStyleChild |= 1;
    }
    basedUIView_initialize(&self->base);
    self->base.viewId = 2;
    self->rootView = &uiViewGuards.playStyleBase;
    self->secondView = &playStyleGroupCreateView;
    self->rootView->vfunc0();
    self->secondView->vfunc0();
    basedUIView_setRootView(&self->base, self->rootView);
    self->entryCount = 0;
    self->cursor = 0;
}

// playStyleSelUIView viewWillApper (0x020aac30): a pending selection with code 3 or 4 pushes the second view and returns;
// otherwise the pending flag clears, the saved entry is popped (or state cleared), and the title dialog is shown
void playStyleSelUIView_viewWillApper(PlayStyleSelUIView *self) {
    u8 *pending = &menuReturnFlag;
    s32 isEmpty;

    if (*pending != 0) {
        s8 codeSigned = (s8)((s8)screenFlags.lobbyNextScreen - 3);
        u8 code = (u8)codeSigned;

        if (code <= 1) {
            basedUIView_push_view(&fileSelCtrl.base, self->secondView);
            return;
        }
        *pending = 0;
    }
    isEmpty = (self->entryCount == 0);
    if (isEmpty) {
        self->state = 0;
    } else {
        self->state = 1;
        self->entryCount--;
        self->cursor = (u8)self->entries[self->entryCount];
    }
    if (OS_IsAvailableWireless() == 0) {
        self->cursor = 1;
        knife_title_dialogDisp(0x7ef);
        return;
    }
    knife_title_dialogDisp(0x83b);
}

// playStyleSelUIView leave (0x020aacfc): tail-calls knife_title_dialogDelete
void playStyleSelUIView_leave(void *self) {
    knife_title_dialogDelete();
}

// playStyleSelUIView::move(0): places the list objects right of the screen and slides them in (0x020aad08)
void playStyleSelUIView_move_in(PlayStyleSelUIView *self) {
    fileSelCtrl.uiObjects[19].durationFP = 0;
    fileSelCtrl.uiObjects[19].pos.x = (playStyleSel_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[19].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[20].durationFP = 0;
    fileSelCtrl.uiObjects[20].pos.x = (playStyleSel_slidePositionTable[0].x + 0x100) << 12;
    fileSelCtrl.uiObjects[20].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[21].durationFP = 0;
    fileSelCtrl.uiObjects[21].pos.x = (playStyleSel_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[21].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[22].durationFP = 0;
    fileSelCtrl.uiObjects[22].pos.x = (playStyleSel_slidePositionTable[1].x + 0x100) << 12;
    fileSelCtrl.uiObjects[22].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[23].durationFP = 0;
    fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&playStyleSel_row0Object0, playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row0Object1, playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row1Object0, playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row1Object1, playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// playStyleSelUIView::move(1) (0x020aae54): slides the list objects out to the left
void playStyleSelUIView_move_out(PlayStyleSelUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&playStyleSel_row0Object0, (playStyleSel_slidePositionTable[0].x - 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row0Object1, (playStyleSel_slidePositionTable[0].x - 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row1Object0, (playStyleSel_slidePositionTable[1].x - 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row1Object1, (playStyleSel_slidePositionTable[1].x - 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

// playStyleSelUIView::move(2): places the list objects left of the screen and slides them in (0x020aaf4c)
void playStyleSelUIView_move_in_return(PlayStyleSelUIView *self) {
    fileSelCtrl.uiObjects[19].durationFP = 0;
    fileSelCtrl.uiObjects[19].pos.x = (playStyleSel_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[19].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[20].durationFP = 0;
    fileSelCtrl.uiObjects[20].pos.x = (playStyleSel_slidePositionTable[0].x - 0x100) << 12;
    fileSelCtrl.uiObjects[20].pos.y = playStyleSel_slidePositionTable[0].y << 12;
    fileSelCtrl.uiObjects[21].durationFP = 0;
    fileSelCtrl.uiObjects[21].pos.x = (playStyleSel_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[21].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[22].durationFP = 0;
    fileSelCtrl.uiObjects[22].pos.x = (playStyleSel_slidePositionTable[1].x - 0x100) << 12;
    fileSelCtrl.uiObjects[22].pos.y = playStyleSel_slidePositionTable[1].y << 12;
    fileSelCtrl.uiObjects[23].durationFP = 0;
    fileSelCtrl.uiObjects[23].pos.x = sListPanelPos[0] << 12;
    fileSelCtrl.uiObjects[23].pos.y = (sListPanelPos[1] + sListPanelHiddenY) << 12;
    UIObject_movePos(&playStyleSel_row0Object0, playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row0Object1, playStyleSel_slidePositionTable[0].x << 12, playStyleSel_slidePositionTable[0].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row1Object0, playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&playStyleSel_row1Object1, playStyleSel_slidePositionTable[1].x << 12, playStyleSel_slidePositionTable[1].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, sListPanelPos[1] << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
}

// playStyleSelUIView::move(3) (0x020ab098): slides the list objects out to the right
void playStyleSelUIView_move_out_return(PlayStyleSelUIView *self) {
    s32 duration = sViewMoveFrames;
    UIObject_movePos(&playStyleSel_row0Object0, (playStyleSel_slidePositionTable[0].x + 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row0Object1, (playStyleSel_slidePositionTable[0].x + 0x100) << 12, playStyleSel_slidePositionTable[0].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row1Object0, (playStyleSel_slidePositionTable[1].x + 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&playStyleSel_row1Object1, (playStyleSel_slidePositionTable[1].x + 0x100) << 12, playStyleSel_slidePositionTable[1].y << 12, duration, ANIMATION_CURVE_EASE_IN);
    UIObject_movePos(&fileSelListPanel, sListPanelPos[0] << 12, (sListPanelPos[1] + sListPanelHiddenY) << 12, duration, ANIMATION_CURVE_EASE_IN);
}

#define CTRL (&fileSelCtrl)

// playStyleSelUIView::update() (0x020ab190): state machine of the play style select screen:
// 0/1 slide in, 2 choose (single player / wireless), 3 pop the view, 4 wait for the wireless link and push the second
// view, 5 wait for the exchange request and start the save data exchange, 6 wait for its end, 7 countdown
void playStyleSelUIView_update(PlayStyleSelUIView *self) {
    PlayStyleOamRows oamRows = playStyleSel_oamRowTable;
    void *wirelessManager = Knife_Comm_WirelessManager_getInstance();
    s32 wirelessState = ((Knife::Comm::WirelessManager *)(wirelessManager))->getState();
    s32 i;
    s32 oldChoice;
    s32 slot;
    s32 sel;
    volatile u32 *dispcnt;

    switch (self->state) {
    case 0:
        playStyleSelUIView_clearScreen(self);
        playStyleSelUIView_move_in(self);
        self->state = 2;
        break;
    case 1:
        playStyleSelUIView_move_in_return(self);
        self->state = 2;
        break;
    case 2:
        dispcnt = (volatile u32 *)0x04001000;
        *dispcnt = (*dispcnt & ~0x1f00) | 0x1900;
        if (UIObject_getDurationRatio(&playStyleSel_row0Object0) == 0x1000) {
            oldChoice = (s8)self->cursor;
            switch (keysPressed) {
            case 0x80:
                self->cursor = oldChoice + 1;
                break;
            case 0x40:
                self->cursor = oldChoice - 1;
                break;
            case 2:
                self->state = 3;
                playStyleSelUIView_move_out_return(self);
                SoundReq(0x44);
                break;
            case 1:
                if (oldChoice == 0) {
                    if (wirelessState == 0) {
                        Knife_Comm_WirelessManager_turnOn(wirelessManager, 0);
                        self->state = 4;
                        sel = (s8)self->cursor;
                        sel = (s8)self->cursor;
                    slot = self->entryCount;
                        self->entryCount = slot + 1;
                        self->entries[slot] = sel;
                        playStyleSelUIView_move_out(self);
                        SoundReq(0x3e);
                    }
                } else if (oldChoice == 1) {
                    self->state = 5;
                    MachiukeStart();
                    sel = (s8)self->cursor;
                    slot = self->entryCount;
                    self->entryCount = slot + 1;
                    self->entries[slot] = sel;
                    playStyleSelUIView_move_out(self);
                    SoundReq(0x3e);
                }
                break;
            }
            if (OS_IsAvailableWireless() != 0) {
                clamp_s8((signed char &)self->cursor, 0, 1);
            } else {
                clamp_s8((signed char &)self->cursor, 1, 1);
            }
            if (oldChoice != (s8)self->cursor) {
                SoundReq(0x3d);
            }
            CTRL->uiObjects[3].durationFP = 0;
            CTRL->uiObjects[3].pos.x = playStyleSel_cursorPosTable[(s8)self->cursor].x << 12;
            CTRL->uiObjects[3].pos.y = playStyleSel_cursorPosTable[(s8)self->cursor].y << 12;
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 3);
        }
        break;
    case 3:
        if (UIObject_getDurationRatio(&playStyleSel_row0Object0) == 0x1000) {
            basedUIView_pop_view(&fileSelCtrl.base);
        }
        break;
    case 4:
        if (UIObject_getDurationRatio(&playStyleSel_row0Object0) == 0x1000 && wirelessState == 2) {
            basedUIView_push_view(&fileSelCtrl.base, self->secondView);
        }
        break;
    case 5:
        if (ComGetStatus() & 0x40) {
            gameState.playerCount = CountBits(ComGetStatus() & 0xf);
            exchange_savedata();
            self->state = 6;
        }
        break;
    case 6:
        if (is_exchange_savedata_end()) {
            ComFinishNoResult();
            self->timer = 1;
            self->state = 7;
        }
        break;
    case 7:
        if (--self->timer == 0) {
            fileSelCtrl.pendingFlag = 0x84;
        }
        break;
    }
    for (i = 0; i < 2; i++) {
        if ((s8)self->cursor == i) {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, oamRows.index[i][0]);
        } else {
            fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, oamRows.index[i][1]);
        }
    }
    fileSelUIViewCtrl_addOamEntry_0ad964(CTRL, 0x17);
}

// Clears the text screen of the view and sends it to both screen layers.
void playStyleSelUIView_clearScreen(PlayStyleSelUIView *self) {
    FileSelectionTilemap *&bg1 = fileSelBuffers.bg1;
    MIi_CpuClear32(0, bg1, sizeof(FileSelectionTilemap));
    DC_FlushRange(bg1, sizeof(FileSelectionTilemap));
    subTaskSendScr(1, bg1, 0, sizeof(FileSelectionTilemap));
    subTaskSendScr(2, bg1, 0, sizeof(FileSelectionTilemap));
}

// playStyleSelUIView slot 2 (0x020ab520): empty
void playStyleSelUIView_vfunc2(void *self) {
}
