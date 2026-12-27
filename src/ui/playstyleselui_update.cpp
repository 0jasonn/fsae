#include "engine/functions.h"
#include "game/clamp_api.h"
#include "ui/exchange_savedata_api.h"
#include "knife/message/playstyle_update.h"
#include "knife/comm/wireless_manager.h"
#include "ui/shared_menu_state.h"
#include "ui/fileselui.h"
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
