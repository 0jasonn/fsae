#include "engine/functions.h"
#include "game/bganm_api.h"
#include "game/player.h"
#include "engine/scr.h"
#include "engine/obj_move_func.h"
#include "global.h"
#include "game/multiplay_main.h"
#include "game/mathutil.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "engine/task_state.h"
#include "game/warp.h"
#include "game/time_bonus.h"
#include "engine/blend_request.h"
#include "engine/frame_counter.h"
#include "engine/player.h"
#include "game/dispctrl_api.h"
#include "engine/data_0212c540.h"

// Multiplayer main loop and warp-out: multiplay_main, warp_check, time_bonus, get_time_bonus, multiplay_warp.

// Per-frame main of the multiplayer game (multiplay_main, 0x02047e34).

void multiplay_main(void) {
    u8 current;
    u8 other;
    s16 distX;
    s16 distY;

    if (CommFrameSync() != 0) {
        CommUpdateJoy();
        if (frameCounter.pauseRequest != 0 || CommKeyCheck(8) != 0) {
            Pause();
            Cockpit();
            CommFrameUpdate();
            return;
        }
        if (playerKeysPrev[0] & 0x1000) {
            BindPlayer(0);
            if (playerWork[0].paletteBits.bind == 0) {
                playerWork[0].interactDelay = 0x2d;
            }
        }
        if (playerKeysPrev[1] & 0x1000) {
            BindPlayer(1);
            if (playerWork[1].paletteBits.bind == 0) {
                playerWork[1].interactDelay = 0x2d;
            }
        }
        if (playerKeysPrev[2] & 0x1000) {
            BindPlayer(2);
            if (playerWork[2].paletteBits.bind == 0) {
                playerWork[2].interactDelay = 0x2d;
            }
        }
        if (playerKeysPrev[3] & 0x1000) {
            BindPlayer(3);
            if (playerWork[3].paletteBits.bind == 0) {
                playerWork[3].interactDelay = 0x2d;
            }
        }
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance()) && frameCounter.playersBoundPrev == 0 && frameCounter.playersBound == 0) {
            playerWork[0].paletteBits.partner = 0;
            playerWork[1].paletteBits.partner = 0;
            current = *Knife_Single_SinglePlay_GetInstance();
            if (mapState.target == playerWork[current].entity) {
                distX = (s16)abs_s32(playerWork[current].entity->x.HALF.HI - mapState.scrollX - 0x80) * 2;
                distY = (s16)abs_s32(playerWork[current].entity->y.HALF.HI - mapState.scrollY - 0x60) * 2;
                if (distX >= 0x120 || distY >= 0xe0) {
                    playerKeysPrev[current] |= 0x1000;
                    BindPlayer(current);
                    playerWork[current].paletteBits.bind |= 1;
                }
            }
            if (Knife_Single_SinglePlay_GetInstance()[1] != 0) {
                other = *Knife_Single_SinglePlay_GetInstance() ^ 1;
                playerKeysPrev[other] |= 0x1000;
                playerWork[other].entity->iframes = 0xfe;
                playerWork[other].paletteBits.partner = 1;
            }
            if (playerWork[0].paletteBits.bind != 0 && (playerKeysPrev[0] & 0x1000)) {
                playerKeysPrev[0] &= 0x170c;
            }
        }
        if (cockpitState.item != 0xff && frameCounter.playersBoundPrev == 0 && frameCounter.pauseRequest == 0) {
            if (gameState.frameCount < 0x57e04) {
                gameState.frameCount++;
            }
        }
        if ((frameCounter.frame & 0xff) == 0) {
            CalcItemLevel();
        }
        gameState.warpPlayerMask = 0;
        frameCounter.frame++;
        Encounter();
        objMoveFunc();
        ShikakeMove();
        ScrollMove();
        BgAnm();
        StopBlockManager();
        func_0208309c();
        Cockpit();
        func_02083fb8();
        PlayerTrans();
        radarRefresh();
        DrawEntities();
        VGroupManager();
        if (frameCounter.stopRequest != 0) {
            ComFinishNoResult();
            SoundReq(0x80040000);
            SoundInit();
            taskStep += 2;
            taskSubStep = 0;
            objActionsFrozen = 1;
            frameCounter.timer = 0xb4;
            if (gameState.stageNo == 5) {
                UnlockTokiWave();
            }
            return;
        }
        if (warp_check() != 0) {
            ComFinishNoResult();
            WarpPlayer();
            Scene_SetFlag5();
            SoundReq(0x80040000);
            SoundInit();
            cockpitState.mode = 2;
            gameState.clearState = 2;
            data_0212c520 = 1;
            taskStep++;
            taskSubStep = 0;
        }
        Random();
        savedRandomSeed = randomSeed;
        CommFrameUpdate();
    } else {
        playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = 0;
    }
}

extern const u16 timeBonusThresholds[];
extern const u16 timeBonusThresholdsAlt[];
extern const u16 *const timeBonusValues[];
extern const u16 *const timeBonusValuesAlt[];

BOOL warp_check(void) {
    u8 i;
    for (i = 0; i < gameState.playerCount; i++) {
        if (!(playerWork[i].statusFlags & 1)) {
            if (playerWork[i].entity->health != 0) {
                continue;
            }
        }
        return FALSE;
    }
    return (ComGetStatus() & 0xf) == gameState.warpPlayerMask;
}

void time_bonus(void) {
    u32 seconds = gameState.frameCount / 60;
    int playerCount = gameState.playerCount;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        playerCount = 1;
    }
    TelopRequest(0x3ea);
    telopRequest.params[0] = (u16)(seconds / 60);
    telopRequest.params[1] = (u16)(seconds % 60);
    telopRequest.params[2] = get_time_bonus();
    telopRequest.params[3] = (u16)playerCount;
}

u16 get_time_bonus(void) {
    u8 i;
    u32 seconds = gameState.frameCount / 60;
    const u16 *const *bonusValues = timeBonusValues;
    const u16 *bonusThresholds = timeBonusThresholds;
    if (gameState.gameMode == 6) {
        bonusThresholds = timeBonusThresholdsAlt;
        bonusValues = timeBonusValuesAlt;
    }
    for (i = 0; i < 7; i++) {
        if (seconds < bonusThresholds[i]) {
            break;
        }
    }
    return bonusValues[gameState.playerCount][i];
}

// Warp-out sequence of the multiplayer stage (multiplay_warp, 0x020483f8).
typedef struct WarpSfxList {
    u32 ids[4];
} WarpSfxList;

extern u32 data_0216efac[4]; // sound ids in the order the players are announced
extern const WarpSfxList multiplayWarpSfx;  // multiplayWarpSfx
extern const u16 multiplayWarpSfxTimes[2];  // multiplayWarpSfxTimes: timer values at which the sounds play
extern u16 playerKeysPrev[];

void multiplay_warp(void) {
    u8 i;
    u8 j;
    u8 next;
    u16 bonus;
    WarpSfxList sfx;
    u16 timer;

    for (i = 0; i < 4; i++) {
        playerKeys[i] = 0;
        playerKeysPrev[i] = playerKeys[i];
    }
    switch (taskSubStep) {
    case 0:
        data_0212c540.flags = 1;
        frameCounter.timer = 0x3c;
        taskSubStep++;
        break;
    case 1:
        if (frameCounter.timer-- == 0) {
            frameCounter.timer = 0x3c;
            if (gameState.active != 0 && gameState.phaseTimer == 0) {
                taskSubStep = 3;
            } else {
                time_bonus();
                taskSubStep++;
            }
        }
        sfx = multiplayWarpSfx;
        timer = frameCounter.timer;
        if (timer == multiplayWarpSfxTimes[0]) {
            for (i = 0; i < 4; i++) {
                data_0216efac[i] = sfx.ids[i];
            }
            if (gameState.playerCount != 4) {
                for (i = 0; i < gameState.playerCount - 1; i++) {
                    j = i + (u32)Random() % (u32)(3 - i);
                    data_0216efac[i] = data_0216efac[j];
                    data_0216efac[j] = sfx.ids[i];
                }
            }
            SoundReq(*(u32 *)((u8 *)&data_0216efa8 + 0x10));
        } else if (timer == multiplayWarpSfxTimes[1]) {
            for (i = 0; i < gameState.playerCount - 1; i++) {
                SoundReq(data_0216efac[i]);
            }
        }
        break;
    case 2:
        if (frameCounter.timer-- == 0) {
            bonus = get_time_bonus();
            frameCounter.timer = 0x3c;
            gameState.rupeeBonusFlags |= 0x80;
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                for (i = 0; i < gameState.playerCount; i++) {
                    AddRupee(playerWork[i].entity, (s16)bonus);
                }
            } else {
                AddRupee(playerWork[0].entity, (s16)bonus);
            }
            gameState.rupeeBonusFlags &= 0x7f;
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                if (gameState.active != 0 && gameState.phaseFlags == 0x4f) {
                    GetSetWork(0x51, 0, 0);
                } else if (gameState.difficulty == 2 && gameState.phaseTimer < 0xb) {
                    GetSetWork(0x51, 0, 0);
                } else if (gameState.periodicFlag == 0 && gameState.active == 0 && gameState.stageNo != 5
                           && gameState.stageNo != 6) {
                    GetSetWork(0x51, 0, 0);
                } else if ((u8)(gameState.stageNo + 0xfb) <= 1 && gameState.phaseTimer < 2) {
                    GetSetWork(0x51, 0, 0);
                }
            }
            taskSubStep++;
        }
        break;
    case 3:
        if (frameCounter.timer-- == 0) {
            gameState.clearState = 3;
            taskSubStep++;
            if (gameState.stageNo == 5) {
                UnlockTokiWave();
            }
        }
        break;
    case 4:
        if (gameState.clearState == 4) {
            SoundReq(0x1a);
            for (i = 0; i < gameState.playerCount; i++) {
                if (playerWork[i].entity != NULL) {
                    playerWork[i].entity->spriteSettings.draw = 0;
                }
            }
            taskSubStep++;
        }
        break;
    case 5:
        if (blendRequest.blendEnabled == 0) {
            gameState.clearState = 5;
            FadeSet(1, 8);
            taskSubStep++;
        }
        break;
    case 6:
        next = 6;
        if (blendRequest.blendEnabled == 0) {
            gameState.totalFrameCount += gameState.frameCount;
            if (gameState.phaseFlags == 0x80) {
                next = 5;
                Task_Chain(next);
                ChangeSubTask(next);
            } else if (!GameState_UpdatePhase()) {
                taskStep = 1;
                taskSubStep = 0;
            } else {
                if (gameState.gameMode == 2 || gameState.active != 0) {
                    Task_Chain(6);
                    next = 5;
                } else if (gameState.stageNo >= 5) {
                    if ((u8)(gameState.stageNo + 0xfb) <= 1) {
                        ClearNewStageUpdate();
                        Task_Chain(next);
                        next = 5;
                    } else {
                        next = 5;
                        Task_Chain(next);
                    }
                } else {
                    Task_Chain(4);
                    next = 5;
                }
                ChangeSubTask(5);
            }
            ChangeSubTask(next);
            ObjWorkPoolClear();
            ObjMoveInit();
            DispCtrlClear();
            return;
        }
        break;
    }
    frameCounter.frame++;
    objMoveFunc();
    ScrollMove();
    BgAnm();
    func_0208309c();
    Cockpit();
    VGroupManager();
    PlayerTrans();
    DrawEntities();
}
