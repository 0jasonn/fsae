#include "engine/functions.h"
#include "game/multiplay.h"
#include "engine/task_state.h"
#include "global.h"
#include "engine/disp_reset.h"
#include "engine/local_player_index.h"
#include "game/clearbuf.h"
#include "game/player.h"
#include "game/randomset.h"
#include "game/bginit.h"
#include "game/check.h"
#include "knife/comm/singleplay_init.h"
#include "game/shikake.h"
#include "engine/player.h"
#include "engine/display_state.h"
#include "engine/frame_counter.h"
#include "game/cockpit.h"
#include "game/jyouchuu.h"
#include "game/encnt.h"
#include "game/makemap.h"
#include "game/keyclear_api.h"
#include "game/trianglewin.h"
#include "engine/irq.h"
#include "engine/vblank_request.h"
#include "game/multiplay_main.h"
#include "engine/obj_move_func.h"
#include "engine/com_work.h"
#include "knife/comm/commframe_sync.h"
#include "engine/scr.h"
#include "game/bganm_api.h"
#include "game/zelda_fade.h"
#include "game/mathutil.h"
#include "knife/comm/commupdatejoy.h"
#include "game/warp.h"
#include "game/time_bonus.h"
#include "engine/blend_request.h"
#include "game/dispctrl_api.h"
#include "engine/data_0212c540.h"

// The multiplayer game (modules game00, multiplay, makemap, zelda_fade and multiplay_main): the task of every phase
// (game00TaskTable), the steps of the stage build (multiplayMakemapTable), the start demo and wipe, the main step of a
// running stage and its warp out.

void multiplay_dummy(void);
void multiplay_init(void);
void multiplay_restart(void);
void multiplay_sync(void);
void multiplay_makemap(void);
void multiplay_startdemo(void);
void multiplay_main(void);
void multiplay_warp(void);
void makemap_00(void);
void makemap_sync_0204794c(void);
void makemap_nop_020479d4(void);

// Timer values at which multiplay_warp plays the sounds of the players
static u16 multiplayWarpSfxTimes[] = {0x23, 0x19};
// Steps of the stage build, by taskSubStep
static void (*multiplayMakemapTable[])(void) = {makemap_00, makemap_sync_0204794c, makemap_nop_020479d4, makemap_30};
// Task of every phase of a multiplayer game, by taskStep
static void (*game00TaskTable[])(void) = {
    multiplay_init,    multiplay_restart,   multiplay_sync, multiplay_dummy, multiplay_dummy, multiplay_dummy,
    multiplay_makemap, multiplay_startdemo, zelda_fade,     multiplay_main,  multiplay_warp,  multiplay_gameover,
};

// game00_select (0x02047454): runs the task for the current phase byte.
void game00_select(void) {
    game00TaskTable[taskStep]();
}

// Bumps the state byte; the multiplay dummy task only advances the phase counter.
void multiplay_dummy(void) {
    taskStep++;
}

// multiplay_init (0x02047490): resets the display and the multiplay work once the blend request is idle. Copies the
// low two bits of each player's status word (comWork.recv[i].bits) into bits 2-3 of the player flag byte, clears the
// player work, points localPlayerWork at the local player's slot and advances the state byte.
void multiplay_init(void) {
    int i;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    MultiWorkInit();
    for (i = 0; i < 4; i++) {
        playerWork[i].paletteBits.color = comWork.recv[i].bits.playerColor;
    }
    PlWorkClear();
    frameCounter.stopRequest = 0;
    localPlayerWork = &playerWork[localPlayerIndex];
    taskStep++;
}

// multiplay_restart (0x02047564): starts the next floor of a multiplay game. The per-player state (counters, kakera,
// held item, health, hearts and the packed power/defense/speed counters of the nut bits) is restored from the saved
// record multiSaveBlock when a game is being continued (gameState.continueFlag) and saved into it otherwise; then the display,
// work buffers and scene are reset and the multiplay state byte advances.
void multiplay_restart(void) {
    int i;

    gameState.keys[0] = gameState.keys[1] = gameState.keys[2] = gameState.keys[3] = 0;
    gameState.targetX = gameState.targetY = 0;
    gameState.clearState = 1;
    gameState.radarFlags &= 1;
    gameState.frameCount = 0;
    gameState.battleBgmCount = 0;
    gameState.currentBgmId = 0xffff;
    if (gameState.continueFlag != 0) {
        for (i = 0; i < 4; i++) {
            gameState.rupees[i] = multiSaveBlock.counters[i];
            gameState.kakeraCount[i] = multiSaveBlock.kakeraCount[i];
            gameState.heldItems[i] = multiSaveBlock.heldItems[i];
            gameState.health[i] = multiSaveBlock.health[i];
            gameState.maxHearts[i] = multiSaveBlock.maxHearts[i];
            playerWork[i].nutBits.power = multiSaveBlock.nutBits[i] & 3;
            playerWork[i].nutBits.defense = (multiSaveBlock.nutBits[i] >> 2) & 3;
            playerWork[i].nutBits.speed = (multiSaveBlock.nutBits[i] >> 4) & 3;
        }
        gameState.score = multiSaveBlock.score;
        gameState.reviveCount = multiSaveBlock.reviveCount;
    } else {
        for (i = 0; i < 4; i++) {
            multiSaveBlock.counters[i] = gameState.rupees[i];
            multiSaveBlock.kakeraCount[i] = gameState.kakeraCount[i];
            multiSaveBlock.heldItems[i] = gameState.heldItems[i];
            multiSaveBlock.health[i] = gameState.health[i];
            multiSaveBlock.maxHearts[i] = gameState.maxHearts[i];
            multiSaveBlock.nutBits[i] = playerWork[i].nutBits.power | (playerWork[i].nutBits.defense << 2) | (playerWork[i].nutBits.speed << 4);
        }
        multiSaveBlock.score = gameState.score;
        multiSaveBlock.reviveCount = gameState.reviveCount;
    }
    affineSlotUsedMask = data_0212c540.flags = 0;
    markerTarget = 0;
    DispReset();
    RandomSetInit();
    ClearWorkBuffer();
    Scene_ResetOverlayState();
    MessageInitialize();
    TelopInitialize();
    MIi_CpuClearFast(0, hudTileMap, 0x1000);
    CalcHeartLevel();
    StopBlockInit();
    PlWorkReset();
    taskStep++;
    ChangeSubTask(6);
}

// Waits until the players are in step (ComRequest 4), saves the random seed and goes to the next step.
void multiplay_sync(void) {
    switch (taskSubStep) {
    case 0:
        ComRequest(4);
        taskSubStep++;
        break;
    case 1:
        if (WXC_GetStateCode() != 1) {
            return;
        }
        savedRandomSeed = randomSeed;
        taskStep++;
        taskSubStep = 0;
        break;
    }
}

// Runs the current part of the stage build (multiplayMakemapTable, by taskSubStep).
void multiplay_makemap(void) {
    multiplayMakemapTable[taskSubStep]();
}

// First step: resets objects, BG, movement, checks and player work, gives the players their held items and blanks the
// screen.
void makemap_00(void) {
    u8 i;
    ObjWorkPoolClear();
    BgInit();
    ObjMoveInit();
    CheckInit();
    ShikakeInit();
    VGroupInit();
    InitObjColor();
    MemClearFast(data_0212caf0, 0x1c0);
    PlWorkReset();
    for (i = 0; i < 4; i++) {
        playerWork[i].heldItem = gameState.heldItems[i];
    }
    gameState.themeNo = 0;
    CgLoad(2);
    DataLoad(0x10);
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    taskSubStep++;
    makemapState = 0;
    frameCounter.timer = 0xa;
    SetCgColor(0, 0);
    SetCgColor(0xe, 0xffff);
    displayState.displayFlags = 0;
    *(u32 *)0x04000000 = ConvertDispCntToTWL(0, *(u32 *)0x04000000);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
}

// Waits until the players are in step (ComRequest 4, WXC state 1), then goes on to the last step, skipping the empty
// one.
void makemap_sync_0204794c(void) {
    switch (makemapState) {
    case 0:
        ComRequest(4);
        makemapState++;
        break;
    case 1:
        if (WXC_GetStateCode() == 1) {
            makemapState++;
        }
        break;
    case 2: {
        u8 zero = 0;
        taskSubStep += 2;
        makemapState = zero;
        effectState.entryCount = zero;
        break;
    }
    }
}

// Empty step: the step before jumps over it.
void makemap_nop_020479d4(void) {
}

// Last step of the stage build: resets the display and the input state, finishes the
// cockpit and cell set-up and advances the scene. The key words are cleared in one chained assignment: that is what
// gives the ROM's store order.
void makemap_30(void) {
    *(u32 *)0x04000000 = ConvertDispCntToTWL(0, *(u32 *)0x04000000);
    displayState.displayFlags = 0;
    randomSeed = savedRandomSeed;
    FloorInit();
    if (gameState.stageNo == 5) {
        LoadTokiWave();
    }
    AutoSet();
    LoadJyouchuu();
    CockpitInit();
    CheckPlsSet();
    Encnt_Reset();
    playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = playerKeysPrev[0] = playerKeysPrev[1] =
        playerKeysPrev[2] = playerKeysPrev[3] = keysHeld = keysPressed = 0;
    frameCounter.timer = 0x1e;
    objActionsFrozen = 1;
    soundReqBlocked = 0;
    data_0212c520 = 1;
    SetCgColor(0, 0);
    displayState.savedFlags = displayState.displayFlags;
    displayState.displayFlags = 0;
    taskSubStep = 0;
    taskStep++;
    gameState.continueFlag = 0;
}

// multiplay_startdemo() (0x02047b14): the start demo of a multiplayer stage: asks the communication layer for the start
// sync, then clears the frame counters, arms the shared enemy state, sets up the circle/triangle windows and the fade, spawns
// the start actors and plays the start sound.
void multiplay_startdemo(void) {
    switch (taskSubStep) {
    case 0:
        ComRequest(4);
        taskSubStep++;
        break;
    case 1:
        if (WXC_GetStateCode() != 1) {
            break;
        }
        taskStep++;
        taskSubStep = 0;
        objActionsFrozen = 0;
        data_0212c520 = 0;
        frameCounter.frame = 0;
        frameCounter.wipeSize = 0;
        frameState.frameCount = 0;
        frameCounter.timer = 0x78;
        randomSeed = savedRandomSeed;
        ComRequest(5);
        if (gameState.periodicFlag == 0) {
            Enemy_ArmSharedState();
        }
        displayState.displayFlags = displayState.savedFlags | 0x1740;
        InitCircleWindow(0x1f, 0);
        MakeTriangleWindow(0x80, 0x60, 1, 0);
        FadeClear();
        GetSetWork(0x10, 0, 0);
        if (gameState.radarFlags & 1) {
            gameState.radarFlags |= 2;
            GetSetWorkSp(0x2e, 0, 0xf0);
        } else {
            GetSetWorkSp(0x2e, 0, 0);
        }
        MemClearFast(&comWork.next, 0x34);
        SoundReq(0x80010000);
        SoundReq(0x58);
    }
    VGroupManager();
}

// zelda_fade() (0x02047c9c): the triangle wipe at the start of a multiplayer stage. Once the frame sync is complete it
// clears the keys, grows the triangle window (frameCounter.wipeSize, by 3 up to 0x8c, then by 4) until it covers the
// screen, then starts the stage BGM, resets the scene step and the message/telop systems, and runs the common per-frame
// tasks. `zero` is set from the loop counter (the ROM copies the 0 from it), and the two packet tags are cleared in
// one chained assignment (the ROM masks the second one).
void zelda_fade(void) {
    u8 i;
    int zero;

    if (CommFrameSync() == 0) {
        return;
    }
    for (zero = i = 0; i < 4; i++) {
        playerKeys[i] = zero;
        playerKeysPrev[i] = playerKeys[i];
    }
    keysPressed = zero;
    keysHeld = zero;
    (keyRing + localPlayerIndex * 0x10)[keyRingFrame & 0xf] = zero;
    randomSeed = savedRandomSeed;
    if (frameCounter.wipeSize < 0x118) {
        MakeTriangleWindow(0x80, 0x60, (s16)frameCounter.wipeSize, (u8)(frameCounter.frame * 5));
        if (frameCounter.wipeSize < 0x8c) {
            frameCounter.wipeSize += 3;
        } else {
            frameCounter.wipeSize += 4;
        }
        frameCounter.frame++;
    } else {
        gameState.isPinch = zero;
        BgmSet();
        StopEffectWindow();
        taskStep++;
        taskSubStep = zero;
        frameCounter.frame = zero;
        gameState.periodicFlag &= 0x7f;
        comWork.send.tag = comWork.next.tag = zero;
        MessageInitialize();
        TelopInitialize();
    }
    objMoveFunc();
    ScrollMove();
    BgAnm();
    UpdateBgScreens();
    Cockpit();
    PlayerTrans();
    DrawEntities();
    VGroupManager();
    CommFrameUpdate();
}

// Main step of a running stage: handles pause and bound players, runs encounters, objects, switches, scrolling and
// drawing, then checks for game over (stopRequest) and the warp out.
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
        UpdateBgScreens();
        Cockpit();
        CheckHits();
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

// Returns TRUE when the players reported by ComGetStatus are all in warpPlayerMask and no player has health 0 or
// statusFlags bit 0 set.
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

// Shows telop 0x3ea with the play time (minutes, seconds), the rupee bonus and the number of players.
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

// Returns the rupee bonus for the play time, by player count and time bracket (gameMode 6 has its own tables).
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

extern u32 warpSfxOrder[4]; // sound ids in the order the players are announced
// The sounds of the four players
static const WarpSfxList multiplayWarpSfx = {{0x23d, 0x23e, 0x240, 0x23f}};
extern u16 playerKeysPrev[];

// End of a stage, by taskSubStep: shows the time bonus with its sounds, adds the bonus rupees (sometimes creating set
// object 0x51), fades out and goes on to the next floor, fairy demo, ranking or stage select.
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
                warpSfxOrder[i] = sfx.ids[i];
            }
            if (gameState.playerCount != 4) {
                for (i = 0; i < gameState.playerCount - 1; i++) {
                    j = i + (u32)Random() % (u32)(3 - i);
                    warpSfxOrder[i] = warpSfxOrder[j];
                    warpSfxOrder[j] = sfx.ids[i];
                }
            }
            SoundReq(*(u32 *)((u8 *)&makemapState + 0x10));
        } else if (timer == multiplayWarpSfxTimes[1]) {
            for (i = 0; i < gameState.playerCount - 1; i++) {
                SoundReq(warpSfxOrder[i]);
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
    UpdateBgScreens();
    Cockpit();
    VGroupManager();
    PlayerTrans();
    DrawEntities();
}
