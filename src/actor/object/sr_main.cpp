#include "engine/functions.h"
#include "actor/object/rupeerush_api.h"
#include "engine/cockpit_state.h"
#include "engine/com_work.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/frame_counter.h"
#include "engine/key_ring.h"
#include "engine/local_player_index.h"
#include "engine/misc.h"
#include "engine/palette_buff.h"
#include "engine/player.h"
#include "engine/scr.h"
#include "game/bganm_api.h"
#include "game/bginit.h"
#include "game/check.h"
#include "game/cockpit.h"
#include "game/jyouchuu.h"
#include "game/multiplay.h"
#include "global.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/singleplay_init.h"
#include "sdk/mi/mi_memory.h"
#include "ui/staffroll.h"
#include "actor/object/objfind_api.h"
#include "actor/object/sr_api.h"
#include "engine/em12_type_masks.h"
#include "engine/map_state.h"
#include "engine/obj_list.h"
#include "engine/vblank_request.h"
#include "actor/object/set3d.h"
#include "game/ending.h"
#include "game/multiplay_main.h"
#include "game/player.h"
#include "knife/app/knife_hud.h"
#include "knife/comm/comm.h"
#include "knife/comm/commupdatejoy.h"

// sr_main.cpp: 0x020779b8 .. 0x020781e8, 3 functions. Address -> name:
//   0x020779b8 sr_makemap, 0x02077b54 sr_start, 0x02077ce8 sr_main

// sr_makemap, 0x020779b8: builds the scene: sets the game state bytes, loads the graphics, clears the key words and
// the cockpit BG buffer, starts the treasure box and rupee rush, and fades in.
void sr_makemap(void) {
    gameState.gameMode = 2;
    gameState.unk_01 = 2;
    gameState.periodicFlag = 1;
    data_0212c550 = data_0212c554;
    BgInit();
    StaffrollLoad();
    LoadJyouchuu();
    CockpitInit();
    CheckPlsSet();
    MIi_CpuClearFast(0, data_021361a0, 0x1000);
    CgLoad(2);
    CgLoad(8);
    DataLoad(9);
    func_020827a8(9);
    playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = playerKeysPrev[0] = playerKeysPrev[1] =
        playerKeysPrev[2] = playerKeysPrev[3] = data_0212c514 = data_0212c510 = 0;
    frameCounter.timer = 0x1e;
    frameCounter.frame = 0;
    data_0212c4f8 = 0;
    data_0212c4b8 = 1;
    data_0212c520 = 1;
    effectState.selection = 0;
    SetCgColor(0, 0);
    displayState.displayFlags |= 0x1640;
    displayState.displayFlags &= ~0x200;
    displayState.bg[0].cnt = 0x1f04;
    displayState.blendAlpha = 0x10;
    data_0212c500++;
    data_0212c4dc = 0;
    setupTreasureBox();
    initRupeeRush();
    FadeSet(0, 8);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
}

// sr_start, 0x02077b54: counts down the start delay of the scene (frameCounter.timer) while the key words stay cleared;
// when it runs out it resets the counters and the message systems and, outside the wireless mode, creates the
// start objects. Then runs the common per-frame tasks.
void sr_start(void) {
    u8 i;
    int zero;

    if (CommFrameSync() == 0) {
        return;
    }
    for (zero = i = 0; i < 4; i++) {
        playerKeys[i] = zero;
        playerKeysPrev[i] = playerKeys[i];
    }
    frameCounter.frame++;
    frameCounter.timer--;
    data_0212c510 = zero;
    data_0212c514 = zero;
    (data_02134cb0 + localPlayerIndex * 0x10)[data_0212c538 & 0xf] = zero;
    if (frameCounter.timer == 0) {
        frameCounter.frame = zero;
        gameState.frameCount = zero;
        data_0212c4b8 = zero;
        data_0212c520 = zero;
        comWork.send.tag = zero;
        comWork.next.tag = zero;
        MessageInitialize();
        TelopInitialize();
        MemClearFast(&effectState, 0x28);
        data_0212c500++;
        data_0212c4dc = zero;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            gameState.unk_6d |= 2;
            GetSetWork(0x10, 0, 0);
            GetSetWorkSp(0x2e, 0, 0xf0);
        }
    }
    data_0212c564();
    ScrollMove();
    BgAnm();
    func_0208309c();
    func_020830ec();
    VGroupManager();
    CommFrameUpdate();
}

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
