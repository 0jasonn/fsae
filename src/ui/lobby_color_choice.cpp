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


// Colour selection step shared by the wireless child and the single-player paths
#define CHANGE_COLOR(PLAYER, KEYS) do { \
    SUBTASK_PLAYER_WORK *status = ((SubtaskStatusWork *)*work)->status;\
    status += PLAYER;\
    u32 lowest = 1;\
    if (PLAYER == 0) {\
        lowest = 0;\
    }\
    u32 flag = status->flag;\
    s8 next = (s8)flag;\
    if ((KEYS) == 0x20) {\
        if (flag > lowest) {\
            next = (s8)(flag - 1);\
        } else {\
            next = 3;\
        }\
    } else if ((KEYS) == 0x10) {\
        if (flag < 3) {\
            next = (s8)(flag + 1);\
        } else {\
            next = (s8)lowest;\
        }\
        side = 1;\
    }\
    if (next != flag) {\
        subtask_setFlag(PLAYER, next);\
        SoundReq(0x3d);\
        (&((SubtaskStatusWork *)*work)->indicatorCountdown)[side] = 4;\
    } \
} while (0)

s32 update_color_choice(void) {
    s32 done = 0;
    s32 one = 1;
    s32 i;

    switch (LOBBY->unk_39) {
    case 0:
        UIObject_movePos(OBJ(0x58), 0x100000, 0, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0x108), 0x100000, 0xc0000, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0x9f8), data_020ded54[4].x << 12, data_020ded54[4].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(0xa50), data_020ded54[4].x << 12, data_020ded54[4].y << 12, data_020de838, ANIMATION_CURVE_EASE_OUT);
        LOBBY->unk_39 = 5;
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            UIObject_movePos(OBJ(0x160), 0x18000, 0xb4000, data_020de83c, ANIMATION_CURVE_EASE_OUT);
        }
        break;
    case 5:
        if (UIObject_getDurationRatio(OBJ(0x9f8)) == 0x1000) {
            done = 1;
        }
        break;
    case 10:
        UIObject_movePos(OBJ(0x58), 0x100000, data_020de834 << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(OBJ(0x108), 0x100000, (data_020de840 + 0xc0) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(OBJ(0x9f8), -0x100000, 0, data_020de838, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(OBJ(0xa50), -0x100000, 0, data_020de838, ANIMATION_CURVE_EASE_IN);
        LOBBY->unk_39 = 0xf;
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            UIObject_movePos(OBJ(0x160), 0x18000, (data_020de840 + 0xb4) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(OBJ(0x9f8)) == 0x1000) {
            LOBBY->timer = 2;
            LOBBY->phase = 8;
            LOBBY->unk_39 = 0;
            ((u8 *)&data_0217d23c)[0xd0] = 1;
            ((u8 *)&data_0217d23c)[0xd1] = 2;
            *(s32 *)(data_0217c23c + 0xf64) = 0;
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(OBJ(0x58)) == 0x1000) {
            LOBBY->phase = 7;
            LOBBY->timer = 0x1e;
            LOBBY->unk_39 = 0;
            knife_title_dialogDelete();
        }
        break;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && is_exchange_savedata_end()) {
        func_0202809c();
    }
    if (done) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (LOBBY->isParent > 0) {
                s32 side = 0;
                u8 **work = &data_0217d348;
                CHANGE_COLOR(LOBBY->isParent, playerKeys[LOBBY->isParent]);
            }
            if (playerKeys[LOBBY->isParent] == 1) {
                LOBBY->phase = 2;
                s8 colorFlag = subtask_getFlag(LOBBY->isParent);
                LOBBY->recvBits = ((u32)LOBBY->isParent << 24 >> 16) | 0x1000 | (colorFlag & 0xff);
            }
        } else {
            if (LOBBY->isParent == 0) {
                s32 side = 0;
                u8 **work = &data_0217d348;
                CHANGE_COLOR(1, data_0212c510);
                UIPos2 pos = data_020ded4c;
                ((UIObject *)LOBBY->objects)[27].durationFP = 0;
                ((UIObject *)LOBBY->objects)[27].pos.x = (u32)pos.x << 12;
                ((UIObject *)LOBBY->objects)[27].pos.y = (u32)pos.y << 12;
                addOamUiObj((GXOamAttr *)(*work + 0x3e0), 0x10, OBJ(0x948));
            }
            if (data_0212c510 == 2) {
                LOBBY->unk_39 = 10;
                SoundReq(0x44);
            }
            if (data_0212c510 == 1) {
                UIObject_movePos(OBJ(0x58), 0x100000, data_020de834 << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(0x108), 0x100000, (data_020de840 + 0xc0) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    UIObject_movePos(OBJ(0x160), 0x18000, (data_020de840 + 0xb4) << 12, data_020de83c, ANIMATION_CURVE_EASE_IN);
                }
                LOBBY->colorOwner[(*(u32 *)(*(u8 **)(((u8 *)&data_0217d23c) + 0x10c) + 0x478) << 28) >> 30] = 1;
                LOBBY->playerFlags[1] = 1;
                LOBBY->unk_39 = 0x14;
                LOBBY->panelMode[1] = 0;
                SoundReq(0x3e);
                SoundReq(0xc7);
            }
        }
    }
    addOamUiObj((GXOamAttr *)(data_0217d348 + 0x3e0), 0x10, OBJ(0x58));
    addOamUiObj((GXOamAttr *)(data_0217d348 + 0x3e0), 0x10, OBJ(0x160));
    addOamUiObj((GXOamAttr *)(data_0217d348 + 0x3e0), 0x10, OBJ(0x108));
    return 0;
}
