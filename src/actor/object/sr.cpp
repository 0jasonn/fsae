#include "engine/functions.h"
#include "actor/object/treasurebox.h"
#include "global.h"
#include "actor/object/objfind_api.h"
#include "engine/obj_list.h"
#include "actor/object/rupeerush_api.h"
#include "knife/comm/comm.h"
#include "game/ending.h"
#include "game/shikake.h"
#include "game/randomset.h"
#include "game/player.h"
#include "game/multiplay.h"
#include "game/clearbuf.h"
#include "game/check.h"
#include "engine/data_0212c540.h"
#include "engine/disp_reset.h"
#include "engine/frame_counter.h"
#include "engine/palette_buff.h"
#include "engine/blend_request.h"
#include "engine/player.h"
#include "engine/misc.h"
#include "engine/task_state.h"
#include "actor/object/sr_api.h"
#include "engine/display_state.h"
#include "engine/random.h"
#include "engine/cockpit_state.h"
#include "engine/com_work.h"
#include "engine/obj_move_func.h"
#include "engine/effect_state.h"
#include "engine/key_ring.h"
#include "engine/local_player_index.h"
#include "engine/scr.h"
#include "game/bganm_api.h"
#include "game/bginit.h"
#include "game/cockpit.h"
#include "game/jyouchuu.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/singleplay_init.h"
#include "sdk/mi/mi_memory.h"
#include "ui/staffroll.h"
#include "engine/em12_type_masks.h"
#include "engine/map_state.h"
#include "engine/vblank_request.h"
#include "actor/object/set3d.h"
#include "game/multiplay_main.h"
#include "knife/app/knife_hud.h"
#include "knife/comm/commupdatejoy.h"
#include "knife/app/knife_app.h"

// The staff roll scene (sr): its step dispatcher and steps, the treasure boxes and the rupee rush played in it, and the
// search of the object lists (getNumberOfObj, findObj).

static u8 rupeeRushState; // cursor into rupeeRushDice, wraps at 15
static u8 rupeeRushLevel;
static u8 rupeeRushDice[15]; // 0 to 14 in shuffled order

extern "C" s32 WXC_GetStateCode(void);
void ComRequest(u8 request); // C++ name _Z10ComRequesth

u8 getRupeeRushDiceIndex(void);
void sr_init(void);
void sr_wait(void);
void sr_makemap(void);
void sr_start(void);
void sr_main(void);
void sr_exit(void);

static const u8 rupeeRushSetId[] = {1, 2, 3}; // set id per level
// (x, y) cell of every chest slot
static const u8 treasureBox_cells[] = {
    26, 28, 27, 28, 28, 28, 29, 28, 33, 28, 34, 28, 35, 28, 36, 28, 26, 30, 26, 32, 36, 30, 36, 32,
};
// (x, y) cell pairs the rupee rush places its objects on
static const u8 rupeeRushCell[] = {
    27, 29, 29, 29, 31, 29, 33, 29, 35, 29, 27, 31, 29, 31, 31, 31, 33, 31, 35, 31, 27, 33, 29, 33, 31, 33, 33, 33,
    35, 33,
};
static void (*srStepTable[])(void) = {sr_init, sr_wait, sr_makemap, sr_start, sr_main, sr_exit}; // indexed by taskStep

// setupTreasureBox (0x02077368): shuffles the 12 chest slots (128 random swaps), picks two distinct random positions
// of the shuffled list for the special chests, and creates the 12 chest objects (two chests per work type slot).
void setupTreasureBox(void) {
    u8 order[12] = {6, 3, 0, 4, 9, 2, 5, 8, 11, 1, 10, 7}; // chest slots, shuffled below
    int swap;
    for (swap = 0; swap < 0x80; swap++) {
        u32 first = Random() % 12;
        u32 second = Random() % 12;
        if (first != second) {
            u8 held = order[first];
            order[first] = order[second];
            order[second] = held;
        }
    }
    u32 special1 = Random() % 12;
    u32 special2;
    do {
        special2 = Random() % 12;
    } while (special1 == special2);
    u32 slot;
    for (slot = 0; slot < 12; slot++) {
        Entity *chest = GetSetWork(12, (u8)((s32)slot / 2), 1);
        if (chest != NULL) {
            u8 cell = order[slot];
            chest->x.HALF.HI = treasureBox_cells[cell * 2] << 4;
            chest->y.HALF.HI = treasureBox_cells[cell * 2 + 1] << 4;
            chest->direction = 0xff;
            chest->layer = 0x4000;
            chest->areaIndex = 0;
            takaraAddEntry(chest, (slot == special1 || slot == special2) ? 8 : 4);
        }
    }
    em12_typeMasks[0] = 0;
}

// getNumberOfObj (0x020774cc): number of objects with the given kind and id
u32 getNumberOfObj(u8 kind, u8 id) {
    int count;
    EntityNode *head;
    EntityNode *node;

    count = 0;
    for (head = objListHeads; head < objListHeads + 8; head++) {
        for (node = head->next; node != head; node = node->next) {
            if (((Entity *)node)->objKind == kind && ((Entity *)node)->objId == id) {
                count++;
            }
        }
    }
    return count;
}

// findObj (0x0207752c): the first object with the given kind and id, or NULL
Entity *findObj(u8 kind, u8 id) {
    EntityNode *head;
    EntityNode *node;

    for (head = objListHeads; head < objListHeads + 8; head++) {
        for (node = head->next; node != head; node = node->next) {
            if (((Entity *)node)->objKind == kind && ((Entity *)node)->objId == id) {
                return (Entity *)node;
            }
        }
    }
    return NULL;
}

// changeRupeeRushLevel (0x0207758c): sets the level and starts the dice at a random cursor
void changeRupeeRushLevel(u8 level) {
    rupeeRushLevel = level;
    rupeeRushState = Random() % 15;
}

// initRupeeRush (0x020775c4): fills the dice with 0..14, then shuffles them with 128 random swaps
void initRupeeRush(void) {
    int i;
    int count;
    int a;
    int b;
    u8 tmp;

    changeRupeeRushLevel(0);
    for (i = 0; i < 15; i++) {
        rupeeRushDice[i] = i;
    }
    count = 0;
    do {
        a = Random() % 15;
        b = Random() % 15;
        if (a != b) {
            tmp = rupeeRushDice[a];
            rupeeRushDice[a] = rupeeRushDice[b];
            rupeeRushDice[b] = tmp;
        }
        count++;
    } while (count < 0x80);
}

// Returns the next value of the shuffled dice and advances the cursor, wrapping after 15.
u8 getRupeeRushDiceIndex(void) {
    u8 *dice = rupeeRushDice;
    u8 index = rupeeRushState++;
    u8 result = dice[index];
    if (rupeeRushState >= 0xf) {
        rupeeRushState = 0;
    }
    return result;
}

// Places one object of the rupee rush on a random cell: an item of the current level, or, with reuseEnemy set while few
// of them exist, an enemy 9 on a cell no other one has.
void setupRupeeRush(int reuseEnemy) {
    Entity *obj;
    Entity *cur;
    u8 cell;
    u8 found;

    if (reuseEnemy != 0 && getNumberOfObj(3, 9) <= gameState.playerCount * 2 + 1) {
        obj = GetEnemyWork(9);
        if (obj != 0) {
            obj->type = rupeeRushLevel;
        }
    } else {
        obj = GetSetWork(0, rupeeRushSetId[rupeeRushLevel], 0);
    }
    if (obj == 0) {
        return;
    }
    if (obj->objKind == 3 && obj->objId == 9) {
        do {
            found = 0;
            cell = getRupeeRushDiceIndex();
            obj->x.HALF.HI = (rupeeRushCell[cell * 2] << 4) + 7;
            obj->y.HALF.HI = (rupeeRushCell[cell * 2 + 1] << 4) + 7;
            cur = (Entity *)objListHeads[4].next;
            while (cur != (Entity *)&objListHeads[4]) {
                if (cur != obj && cur->objKind == 3 && cur->objId == 9 && cur->x.HALF.HI == obj->x.HALF.HI &&
                    cur->y.HALF.HI == obj->y.HALF.HI) {
                    found = 1;
                    break;
                }
                cur = (Entity *)((EntityNode *)cur)->next;
            }
        } while (found != 0);
    } else {
        cell = getRupeeRushDiceIndex();
        obj->x.HALF.HI = (rupeeRushCell[cell * 2] << 4) + 8;
        obj->y.HALF.HI = (rupeeRushCell[cell * 2 + 1] << 4) + 8;
    }
    obj->direction = 0xff;
    obj->layer = 0x4000;
    KemuriSet(obj);
}

// Runs the step of the staff roll scene given by taskStep.
void StaffrollTask(void) {
    srStepTable[taskStep]();
}

// sr_init, 0x02077834: first step of the sr scene (state taskStep): once no blend is running, resets the display,
// the object system and the players, then moves on to the next step.
void sr_init(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ObjMoveInit();
    ObjWorkPoolClear();
    CheckInit();
    ShikakeInit();
    VGroupInit();
    InitObjColor();
    RandomSetInit();
    ClearWorkBuffer();
    MessageInitialize();
    TelopInitialize();
    MemClearFast(data_0212caf0, 0x1c0);
    PlWorkReset();
    playerWork[0].heldItem = playerWork[1].heldItem = playerWork[2].heldItem = playerWork[3].heldItem = 0;
    data_0212c540.flags = affineSlotUsedMask = 0;
    frameCounter.stopRequest = 0;
    displayState.displayFlags |= 0x1000;
    taskStep++;
}

// sr_wait, 0x0207790c: asks the communication layer to sync (request 4) and, once it reports state 1, advances the
// scene step and restarts the object system.
void sr_wait(void) {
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
        ObjWorkPoolClear();
        ObjMoveInit();
        displayState.displayFlags &= 0xefff;
        ComRequest(5);
        return;
    }
}

// sr_makemap, 0x020779b8: builds the scene: sets the game state bytes, loads the graphics, clears the key words and
// the cockpit BG buffer, starts the treasure box and rupee rush, and fades in.
void sr_makemap(void) {
    gameState.gameMode = 2;
    gameState.stageNo = 2;
    gameState.periodicFlag = 1;
    randomSeed = savedRandomSeed;
    BgInit();
    StaffrollLoad();
    LoadJyouchuu();
    CockpitInit();
    CheckPlsSet();
    MIi_CpuClearFast(0, hudTileMap, 0x1000);
    CgLoad(2);
    CgLoad(8);
    DataLoad(9);
    ChangeSubTask(9);
    playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = playerKeysPrev[0] = playerKeysPrev[1] =
        playerKeysPrev[2] = playerKeysPrev[3] = keysHeld = keysPressed = 0;
    frameCounter.timer = 0x1e;
    frameCounter.frame = 0;
    soundReqBlocked = 0;
    objActionsFrozen = 1;
    data_0212c520 = 1;
    effectState.selection = 0;
    SetCgColor(0, 0);
    displayState.displayFlags |= 0x1640;
    displayState.displayFlags &= ~0x200;
    displayState.bg[0].cnt = 0x1f04;
    displayState.blendAlpha = 0x10;
    taskStep++;
    taskSubStep = 0;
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
    keysPressed = zero;
    keysHeld = zero;
    (keyRing + localPlayerIndex * 0x10)[keyRingFrame & 0xf] = zero;
    if (frameCounter.timer == 0) {
        frameCounter.frame = zero;
        gameState.frameCount = zero;
        objActionsFrozen = zero;
        data_0212c520 = zero;
        comWork.send.tag = zero;
        comWork.next.tag = zero;
        MessageInitialize();
        TelopInitialize();
        MemClearFast(&effectState, 0x28);
        taskStep++;
        taskSubStep = zero;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            gameState.radarFlags |= 2;
            GetSetWork(0x10, 0, 0);
            GetSetWorkSp(0x2e, 0, 0xf0);
        }
    }
    objMoveFunc();
    ScrollMove();
    BgAnm();
    UpdateBgScreens();
    DrawEntities();
    VGroupManager();
    CommFrameUpdate();
}

// sr_main, 0x02077ce8: per-frame main of the staff roll scene.
void sr_main(void) {
    KnifeApp *knife;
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
        hud = &knife->hud;
        hud->setEquipItem(0, 0xff);
        hud->setEquipItem(1, 0xff);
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
        objMoveFunc();
        ScrollMove();
        UpdateBgScreens();
        PlayerTrans();
        hud->update(drawBufferIndex);
        CheckHits();
        DrawEntities();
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
        } else if (subTask_staffroll_isReady() == 0) {
            for (cur = (Entity *)objListHeads[4].next; cur != (Entity *)&objListHeads[4]; cur = (Entity *)((EntityNode *)cur)->next) {
                if (cur->objKind == 3 && cur->objId == 9) {
                    em09_kuttsuki_reset(cur);
                    cur->health = 0;
                }
            }
            for (cur = (Entity *)objListHeads[6].next; cur != (Entity *)&objListHeads[6]; cur = (Entity *)((EntityNode *)cur)->next) {
                if (cur->objKind == 6 && cur->objId == 0x3d) {
                    set3d_setWaitOne(cur);
                }
            }
            effectState.subPhase = 3;
        }
        if (effectState.phase == 3) {
            gameState.frameCount++;
            if (gameState.frameCount > 0x3c) {
                taskStep++;
                taskSubStep = 0;
                FadeSet(1, 2);
                return;
            }
        }
        CommFrameUpdate();
    } else {
        playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = 0;
    }
}

// sr_exit, 0x020781e8: once no blend fade is running, resets the display and the object system and starts the ending.
void sr_exit(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ObjWorkPoolClear();
    ObjMoveInit();
    EndingFinish();
}
