#include "engine/functions.h"
#include "knife/message/lobby.h"
#include "knife/message/selectiondialog.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_work.h"
#include "ui/exchange_savedata_api.h"
#include "ui/stagesel_common.h"
#include "ui/view_motion.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "ui/widget/uiobject.h"
#include "ui/oam_entry.h"
#include "engine/com_work.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/comm.h"
#include "knife/message/gamestart.h"
#include "game/keyread.h"
#include "game/eff.h"
#include "engine/subtask_status.h"
#include "engine/screen_globals.h"

#define LOBBY (data_02181860.lobby)
#define OBJ(offset) ((UIObject *)(LOBBY->objects + (offset)))


s32 update_recruits_friends(void) {
    void *manager = func_020909c8();
    s32 state = ((Knife::Comm::WirelessManager *)manager)->getState();
    s32 done = 0;
    s32 i;

    switch (LOBBY->unk_39) {
    case 0:
        UIObject_movePos(OBJ(0), 0x100000, 0, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0x160), 0x18000, 0xb4000, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0xb0), 0x100000, 0xc0000, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0x9f8), data_020ded54[4].x << 12, data_020ded54[4].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0xa50), data_020ded54[4].x << 12, data_020ded54[4].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
        LOBBY->unk_39 = 5;
        break;
    case 5:
        if (UIObject_getDurationRatio(OBJ(0)) == 0x1000) {
            done = 1;
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(OBJ(0x9f8)) == 0x1000) {
            leaveLobby();
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(OBJ(0)) == 0x1000) {
            LOBBY->unk_39 = 0;
            LOBBY->phase = 1;
            if (state == 8) {
                LOBBY->phase = 4;
            }
        }
        break;
    }
    if (Knife_Message_selectionDialog_isModal(pauseDialogWindow)) {
        if (LOBBY->isParent == 0 && LOBBY->playerCount == 1) {
            Knife_Message_selectionDialog_close(pauseDialogWindow);
            LOBBY->unk_a5 = 0;
        }
    } else if (done) {
        if (LOBBY->unk_39 != 0x14) {
            if (Knife_Message_selectionDialog_getResult(pauseDialogWindow) == 1 && ((s8 *)pauseDialogWindow)[4] == 1) {
                UIObject_movePos(OBJ(0), 0x100000, data_020de834 << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0x160), 0x18000, (data_020de840 + 0xb4) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0xb0), 0x100000, (data_020de840 + 0xc0) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0x9f8), -0x100000, 0, data_020de838, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0xa50), -0x100000, 0, data_020de838, ANIMATION_CURVE_EASE_IN);
                LOBBY->unk_39 = 0xf;
                pauseDialogWindow[6] = 0;
                MachiukeStop();
            }
            LOBBY->unk_a5 = 0;
        }
        if (playerKeys[LOBBY->isParent] & 2) {
            done = 1;
            if (LOBBY->isParent == 0) {
                if (LOBBY->playerCount > 1) {
                    LOBBY->unk_a5 = 1;
                    lobby_selection_dialogDisp(0x849, 0, 0);
                } else {
                    UIObject_movePos(OBJ(0), 0x100000, data_020de834 << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(0x160), 0x18000, (data_020de840 + 0xb4) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(0xb0), 0x100000, (data_020de840 + 0xc0) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(0x9f8), -0x100000, 0, data_020de838, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(0xa50), -0x100000, 0, data_020de838, ANIMATION_CURVE_EASE_IN);
                    LOBBY->unk_39 = 0xf;
                }
                SoundReq(0x44);
            } else {
                lobby_selection_dialogDisp(0x84a, 0, 0);
                SoundReq(0x44);
            }
        }
        if (func_020280e0() & 0x40) {
            if (LOBBY->unk_a5 == 0) {
                if (playerKeys[0] & 1) {
                    CountBits(func_020280e0() & 0xf);
                    if (LOBBY->playerCount > 1) {
                        LOBBY->unk_a6 = 1;
                        LOBBY->unk_a7 = 0;
                        if (state == 8) {
                            Knife_Comm_WirelessManager_setEntry(manager, 0);
                        }
                        SoundReq(0x3e);
                    } else {
                        SoundReq(0x40);
                    }
                }
            }
        }
    }
    if (LOBBY->isParent == 0) {
        void *parent = func_020909c8();
        s32 changed = 0;
        if (LOBBY->linkLevel != Knife_Comm_WirelessManager_getLinkLevel(parent)) {
            LOBBY->linkLevel = Knife_Comm_WirelessManager_getLinkLevel(parent);
            changed = 1;
        }
        if (func_02090ecc(parent) == 0) {
            if (LOBBY->updateCounter % 180 == 0 || changed) {
                Knife_Comm_WirelessManager_updateUserGameInfo(parent);
                LOBBY->updateCounter = 0;
            }
        }
        LOBBY->updateCounter++;
    }
    if (LOBBY->unk_39 != 0x14 && LOBBY->phase != 1 && LOBBY->unk_a6 != 0) {
        if (func_020280e0() & 0x40) {
            if (LOBBY->unk_a7 == 8) {
                UIObject_movePos(OBJ(0), 0x100000, data_020de834 << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0x160), 0x18000, (data_020de840 + 0xb4) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0xb0), 0x100000, (data_020de840 + 0xc0) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                *(s32 *)(data_0217c23c + 0xf64) = 2;
                LOBBY->unk_39 = 0x14;
                gameState.playerCount = CountBits(func_020280e0() & 0xf);
                exchange_savedata();
                Knife_Message_selectionDialog_close(pauseDialogWindow);
            }
            LOBBY->unk_a7++;
        } else {
            LOBBY->unk_a6 = 0;
            SoundReq(0x40);
        }
    }
    u8 **oam = &data_0217d348;
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, OBJ(0));
    addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, OBJ(0x160));
    if (LOBBY->isParent == 0) {
        if (LOBBY->playerCount > 1) {
            if (func_020280e0() & 0x40) {
                *(s32 *)(*(u8 **)(LOBBY->objects + 0x104) + 0x14) = 0;
                ResPlayer_SeekAndRefresh(*(void **)(LOBBY->objects + 0x104), 0);
            }
        } else {
            *(s32 *)(*(u8 **)(LOBBY->objects + 0x104) + 0x14) = 0;
            ResPlayer_SeekAndRefresh(*(void **)(LOBBY->objects + 0x104), 1);
        }
        addOamUiObj((GXOamAttr *)(*oam + 0x3e0), 0x10, OBJ(0xb0));
    }
    return 0;
}

