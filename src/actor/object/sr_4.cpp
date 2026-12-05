#include "engine/functions.h"
#include "actor/object/objfind_api.h"
#include "actor/object/rupeerush_api.h"
#include "actor/object/sr_api.h"
#include "engine/cockpit_state.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/em12_type_masks.h"
#include "engine/frame_counter.h"
#include "engine/map_state.h"
#include "engine/obj_list.h"
#include "engine/player.h"
#include "engine/scr.h"
#include "engine/vblank_request.h"
#include "actor/object/set3d.h"
#include "game/cockpit.h"
#include "game/ending.h"
#include "game/multiplay.h"
#include "game/multiplay_main.h"
#include "game/player.h"
#include "global.h"
#include "knife/app/knife_hud.h"
#include "knife/comm/comm.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "ui/staffroll.h"


// sr_main, 0x02077ce8: per-frame main of the staff roll scene.
void sr_main(void) {
    void *knife;
    Knife::Hud::HudManager *hud;
    u16 i;
    u16 frame;
    u8 other;
    Entity *cur;
    int j;

    knife = KnifeApp_getInstance();
    Knife_Single_SinglePlay_GetInstance();
    if (CommFrameSync() != 0) {
        CommUpdateJoy();
        for (i = 0; i < gameState.playerCount; i++) {
            playerWork[i].entity->health = 0x28;
            if (effectState.subPhase >= 2) {
                playerKeysPrev[i] = playerKeys[i] = 0;
            }
        }
        hud = (Knife::Hud::HudManager *)((u8 *)knife + 0x1f8);
        hud->setField70(0, 0xff);
        hud->setField70(1, 0xff);
        frameCounter.frame++;
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (playerKeysPrev[0] & 0x1000) {
                BindPlayer(0);
            }
            if (playerKeysPrev[1] & 0x1000) {
                BindPlayer(1);
            }
            playerWork[0].paletteBits.partner = 0;
            playerWork[1].paletteBits.partner = 0;
            if (Knife_Single_SinglePlay_GetInstance()[1] != 0) {
                other = *Knife_Single_SinglePlay_GetInstance() ^ 1;
                playerKeysPrev[other] |= 0x1000;
                playerWork[other].entity->iframes = 0xfe;
                playerWork[other].paletteBits.partner = 1;
            }
        }
        if (effectState.subPhase < 3) {
            frame = frameCounter.frame;
            if (frame < 0x1518) {
                if (frame % 300 == 0) {
                    changeRupeeRushLevel(frame / 1800);
                    for (j = 0; j < gameState.playerCount; j++) {
                        setupRupeeRush(0);
                    }
                    setupRupeeRush(Random() & 1);
                }
            } else if (frame < 0x1518 + 0xff0) {
                if (frame == 0x1518 + 0x258) {
                    cur = findObj(6, 0x6a);
                    if (cur != 0) {
                        cur->action = 1;
                    }
                }
            } else if (frame < 0x1518 + 0x1e00) {
                em12_typeMasks[0] = 1 << ((frame - 0x2508) / 600);
            } else {
                em12_typeMasks[0] = 0;
            }
        }
        cockpit_call_check();
        data_0212c564();
        ScrollMove();
        func_0208309c();
        PlayerTrans();
        hud->update(data_0212c4c8);
        func_02083fb8();
        func_020830ec();
        VGroupManager();
        cockpitState.redraw = 0;
        if (effectState.subPhase >= 3) {
            if (effectState.selection == 0) {
                displayState.blendCnt = 0x3e50;
                if ((frameCounter.frame & 3) == 0) {
                    if (displayState.blendAlpha != 0x1000) {
                        u16 level = (displayState.blendAlpha & 0xff) - 1;
                        displayState.blendAlpha = level | ((0x10 - level) << 8);
                    } else {
                        displayState.displayFlags &= 0xefff;
                        displayState.blendAlpha = 0x10;
                        displayState.blendCnt = 0x3e50 + 6;
                        effectState.selection = 1;
                    }
                }
            } else {
                displayState.displayFlags &= 0xefff;
                if ((frameCounter.frame & 3) == 0) {
                    if (displayState.blendAlpha != 0x1000) {
                        u16 level = (displayState.blendAlpha & 0xff) - 1;
                        displayState.blendAlpha = level | ((0x10 - level) << 8);
                    } else {
                        if (effectState.phase != 3) {
                            subTask_staffroll_setFlagOff();
                            SoundReq(0x80040005);
                        }
                        effectState.phase = 3;
                    }
                }
            }
        } else if (PM_GetExitFactor() == 0) {
            for (cur = (Entity *)data_0212c6b0[4].next; cur != (Entity *)&data_0212c6b0[4]; cur = (Entity *)((EntityNode *)cur)->next) {
                if (cur->objKind == 3 && cur->objId == 9) {
                    em09_kuttsuki_reset(cur);
                    cur->health = 0;
                }
            }
            for (cur = (Entity *)data_0212c6b0[6].next; cur != (Entity *)&data_0212c6b0[6]; cur = (Entity *)((EntityNode *)cur)->next) {
                if (cur->objKind == 6 && cur->objId == 0x3d) {
                    set3d_setWaitOne(cur);
                }
            }
            effectState.subPhase = 3;
        }
        if (effectState.phase == 3) {
            gameState.frameCount++;
            if (gameState.frameCount > 0x3c) {
                data_0212c500++;
                data_0212c4dc = 0;
                FadeSet(1, 2);
                return;
            }
        }
        CommFrameUpdate();
    } else {
        playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = 0;
    }
}
