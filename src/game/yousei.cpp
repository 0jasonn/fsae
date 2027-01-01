#include "engine/functions.h"
#include "game/bganm_api.h"
#include "engine/scr.h"
#include "global.h"
#include "actor/object/tama11.h"
#include "engine/display_state.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "ui/doorsel.h"
#include "engine/task_state.h"
#include "game/yousei.h"
#include "engine/obj_move_func.h"
#include "engine/map_state.h"
#include "engine/bg_cnt_table.h"
#include "engine/blend_request.h"
#include "engine/cockpit_state.h"
#include "engine/disp_reset.h"
#include "engine/effect_state.h"
#include "engine/palette_buff.h"
#include "engine/vgroup.h"
#include "game/bginit.h"
#include "game/multiplay.h"
#include "knife/comm/singleplay_init.h"
#include "actor/enemy/em12.h"
#include "engine/sound/sound_req.h"
#include "engine/player.h"
#include "actor/object/zeldafade.h"
#include "engine/message_request.h"
#include "game/rupeelevel.h"
#include "game/rank_api.h"
#include "game/clearkey.h"
#include "engine/em12_type_masks.h"

// Fairy (yousei) demo after a stage: the demo task, the scene setup and the steps fade, message, exit and end.

void yousei_fade(void);
void yousei_demo(void);
void yousei_exit(void);
void yousei_end(void);

// Demo step, indexed by taskStep
static void (*yousei_demoTable[])(void) = {yousei_init, yousei_fade, yousei_demo, yousei_exit, yousei_end};
// (x, y) start positions of the players for 2, 3 and 4 players; the high byte of y goes to the player's stateParam
static s16 demolinkPosTable[] = {
    140, 184,   164, 184,
    132, 0x8bc, 152, 184,   172, 0x8bc,
    120, 0x8bc, 140, 184,   164, 184,   184, 0x8bc,
};
static u8 yousei_dataIdByStage[] = {13, 14, 13, 15}; // data id of the fairy demo, indexed by gameState.stageNo
// Message ids of the fairy demo, indexed by gameState.stageNo
static u16 fairyDemoMessageByStage[] = {0x12e, 0x12f, 0x12d, 0x12d};

// Returns 1 when every player has bit 9 (0x200) of the slot flags set. C linkage, as set58 calls it through extern "C".
// (Provisional name.)
int allPlayersClearedDifficulty2(void) {
    s32 i;
    s32 count;

    count = gameState.playerCount;
    for (i = 0; i < count; i++) {
        if ((gameState.slots[i].flags & 0x200) == 0) {
            return 0;
        }
    }
    return 1;
}

// Runs the current demo step (yousei_demoTable); steps 1 to 3 run only on synced frames, followed by the shared update.
void YouseiDemoTask(void) {
    switch (taskStep) {
    case 0:
    case 4:
        yousei_demoTable[taskStep]();
        break;
    case 1:
    case 2:
    case 3:
        if (CommFrameSync() != 0) {
            CommUpdateJoy();
            yousei_demoTable[taskStep]();
            objMoveFunc();
            ScrollMove();
            BgAnm();
            UpdateBgScreens();
            VGroupManager();
            DrawEntities();
            CommFrameUpdate();
        }
        break;
    }
    displayState.displayFlags &= 0xf7ff;
}

// demolink_set (0x02081c50): places each player's demo object at its table position and sets the player's demo state.
void demolink_set(void) {
    u8 i;
    s16 *pos;
    Entity *e;

    pos = GetTablePlNum(demolinkPosTable, 0);
    i = 0;
    while (i < gameState.playerCount) {
        e = Set56_Create(i);
        e->x.HALF.HI = pos[0];
        e->y.HALF.HI = 0x178;
        e->spriteSettings.draw = 1;
        e->spriteSettings.oamPriority = 1;
        e->animationState = 0;
        e->spriteSettings.drawList = 2;
        e->groundFxOffsetY = 3;
        e->drawFlags.shadowMode = 1;
        playerWork[i].state = 2;
        playerWork[i].stateTimer = pos[1];
        playerWork[i].stateParam = pos[1] >> 8;
        i++;
        pos += 2;
    }
    mapState.target = GetSetWork(0xd, 0xb, 0);
}

// yousei_init (0x02081d3c): sets up the fairy demo scene: clears the object, background and message state, loads
// the demo data and resets the display shadow and the effect state.
void yousei_init(void) {
    u8 slot;
    s32 dataId;
    u8 *hud;
    s32 scroll;

    if (blendRequest.blendEnabled != 0) {
        return;
    }
    soundReqBlocked = 0;
    SoundReq(0x80010000);
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ComRequest(5);
    ObjWorkPoolClear();
    ObjMoveInit();
    InitObjColor();
    VGroupInit();
    for (slot = 8; slot < 0x22; slot++) {
        vgroupSlots[slot].state = 0xff;
        vgroupSlots[slot].link = 0xff;
    }
    BgInit();
    TelopInitialize();
    MessageInitialize();
    CgLoad(2);
    DataLoad(0x10);
    if (allPlayersClearedDifficulty2() != 0) {
        dataId = 0x2a;
    } else {
        dataId = yousei_dataIdByStage[gameState.stageNo];
    }
    DataLoad((u16)dataId);
    DataLoad(1);
    hud = (u8 *)hudTileMap;
    MIi_CpuClear16(0, hud, 0x1000);
    MIi_CpuClearFast(0, (void *)0x06000000, 0x800);
    demolink_set();
    YouseiDemoLoad();
    mapState.startX = mapState.scrollX = scroll = 0x20;
    cockpitState.mode = 0;
    cockpitState.bufferIndex = 0;
    displayState.bg[0].scrollY = 0x10000 - scroll;
    displayState.bg[0].buffer = hud;
    displayState.bg[0].cnt = bgCntTable[0x12];
    displayState.displayFlags = 0x40;
    displayState.blendCnt = 0;
    affineSlotUsedMask = 0;
    SetCgColor(0, 0);
    taskStep++;
    taskSubStep = 0;
    em12_typeMasks[0] = 0;
    effectState.timer = 0x1e;
    SoundReq(0x800b0193);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
}

// Fairy demo: after effectState.timer runs out, runs a ZeldaFade, then sets the state of the players to 3 and goes to
// the next step.
void yousei_fade(void) {
    u8 i;

    switch (taskSubStep) {
    case 0:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        displayState.blendCnt = 0x3f40;
        displayState.blendAlpha = 0x70c;
        ZeldaFadeSet(NULL, 1);
        displayState.displayFlags = displayState.displayFlags | 0x1700;
        taskSubStep = taskSubStep + 1;
        return;
    case 1:
        if (ZeldaFadeFlagGet() == 0) {
            return;
        }
        taskStep = taskStep + 1;
        taskSubStep = 0;
        for (i = 0; i < gameState.playerCount; i++) {
            playerWork[i].state = 3;
        }
        ZeldaFadeFinish();
        return;
    }
}

extern u16 playerKeysPrev[];

// Returns 1 while bit 0x1000 is set in the previous keys of any player, else 0.
int yousei_msgFinishWait(void) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        if (playerKeysPrev[i] & 0x1000) {
            return 1;
        }
    }
    return 0;
}

// Returns 0 to 3 for the score: below 1000, below 3000, below 5000, or more.
u32 getRupeeLevel(void) {
    u32 rupees;

    rupees = gameState.score;
    if (rupees < 1000) {
        return 0;
    }
    if (rupees < 0xbb8) {
        return 1;
    }
    if (rupees < 0x1388) {
        return 2;
    }
    return 3;
}

// Requests the message, sets its origin and draw bits and goes to demo step 3.
void rupee_error(u16 message) {
    MessageRequest(message);
    messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
    messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
    goto_nextdemo();
}

// yousei_demo, 0x020820cc. Fairy demo after the stage: taskSubStep waits for the fairy, checks the
// rupee level and the clear keys of every player, and requests the matching message.
void yousei_demo(void) {
    u8 i;
    switch (taskSubStep) {
    case 0:
        if (playerWork[0].entity->action != 2) {
            return;
        }
        taskSubStep++;
        effectState.timer = 0x5a;
        em12_typeMasks[0] |= 0x10;
        break;
    case 1: {
        u16 message;
        if ((em12_typeMasks[0] & 0x20) == 0) {
            return;
        }
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        message = fairyDemoMessageByStage[gameState.stageNo];
        if (allPlayersClearedDifficulty2() != 0) {
            message += 0x32;
        }
        MessageRequest(message);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
        messageRequest.param = gameState.score;
        taskSubStep++;
        break;
    }
    case 2:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        taskSubStep++;
        break;
    case 3:
        if (yousei_msgFinishWait() != 0) {
            return;
        }
        if (getRupeeLevel() == 0) {
            u16 message = 0x131;
            if (allPlayersClearedDifficulty2() != 0) {
                message += 0x32;
            }
            rupee_error(message);
            return;
        }
        switch (gameState.level) {
        case 0:
        case 1:
            if (ClearKeyCheck() >= 1) {
                for (i = 0; i < gameState.playerCount; i++) {
                    if ((gameState.slots[i].flags & 0x200) == 0) {
                        rupee_error(0x137);
                        return;
                    }
                }
            }
            break;
        case 2:
            if (ClearKeyCheck() >= 2) {
                u8 i;
                for (i = 0; i < gameState.playerCount; i++) {
                    if ((gameState.slots[i].flags & 0x800000) == 0) {
                        rupee_error(0x137);
                        return;
                    }
                }
            }
            if (getRupeeLevel() < 2) {
                rupee_error(0x13c);
                return;
            }
            break;
        case 3:
            if (ClearKeyCheck() == 3) {
                u16 message = 0x13d;
                if (allPlayersClearedDifficulty2() != 0) {
                    message += 0x32;
                }
                rupee_error(message);
                return;
            }
            if (getRupeeLevel() < 3) {
                rupee_error(0x13c);
                return;
            }
            break;
        }
        effectState.progress = ClearKeyCheck();
        ClearKeyUpdate(gameState.level);
        MessageRequest(RankCheck() + 0x131);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
        taskSubStep++;
        break;
    case 4:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        taskSubStep++;
        break;
    case 5:
        if (yousei_msgFinishWait() != 0) {
            return;
        }
        em12_typeMasks[0] |= 0x40;
        if ((em12_typeMasks[0] & 0x80) == 0) {
            return;
        }
        SoundReq(0x216);
        SoundReq(0xf);
        for (i = 0; i < gameState.playerCount; i++) {
            playerWork[i].state = 4;
            playerWork[i].stateTimer = 0x78;
        }
        taskSubStep++;
        break;
    case 6:
        if (playerWork[0].entity->action != 2) {
            return;
        }
        em12_typeMasks[0] |= 0x100;
        taskSubStep++;
        effectState.timer = 0x3c;
        break;
    case 7: {
        u16 message;
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        switch (gameState.level) {
        case 1:
            message = ClearKeyCheck() < 1 ? 0x135 : 0x136;
            break;
        case 2:
            message = ClearKeyCheck() < 2 ? 0x138 : 0x139;
            break;
        case 3:
            if (effectState.progress == 3) {
                message = 0x13d;
                if (allPlayersClearedDifficulty2() != 0) {
                    message += 0x32;
                }
            } else {
                message = ClearKeyCheck() < 3 ? 0x13a : 0x13b;
            }
            break;
        }
        MessageRequest(message);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0xe;
        goto_nextdemo();
        break;
    }
    }
}

// Goes to demo step 3.
void goto_nextdemo(void) {
    taskStep = 3;
    taskSubStep = 0;
}

// Waits for the message and then yousei_msgFinishWait, and goes to step 4 with a fade and sound (one more when all
// players cleared difficulty 2).
void yousei_exit(void) {
    switch (taskSubStep) {
    case 0:
        if ((messageRequest.phase & 0x7f) == 6) {
            Status_ArmIfEnabled();
            taskSubStep = taskSubStep + 1;
        }
        break;
    case 1:
        if (yousei_msgFinishWait() == 0) {
            taskStep = 4;
            FadeSet(3, 2);
            SoundReq(2 + 0x210);
            if (allPlayersClearedDifficulty2() != 0) {
                SoundReq(3 + 0x238);
            }
        }
        break;
    }
}

// Once blending is off, resets the display, objects, messages and telop and chains to task 6.
void yousei_end(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x5000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    Task_Chain(6);
}
