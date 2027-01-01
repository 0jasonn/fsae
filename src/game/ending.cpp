#include "engine/functions.h"
#include "actor/enemy/encnt.h"
#include "engine/task_state.h"
#include "global.h"
#include "game/bganm_api.h"
#include "engine/scr.h"
#include "engine/obj_move_func.h"
#include "game/ending.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "game/ending_scene_00.h"
#include "engine/message_request.h"
#include "engine/disp_reset.h"
#include "engine/irq.h"
#include "game/ending_scene.h"
#include "engine/player.h"
#include "game/endinglink.h"
#include "game/ranking.h"

// Ending sequence: nextset, EndingFinish, EndingTask, ending_init, ending_link_init, ending_rescue,
// ending_msgFinishWait, ending_scene_00, ending_scene_01, ending_scene_02, bikkuri, ending_finale, finale_init,
// finale_wait, finale_demo, demo_00, demo_01, yousei_move, finale_end, selectEndingLink.

void demo_00(void);
void demo_01(void);
void ending_init(void);
void ending_rescue(void);
void ending_finale(void);
void finale_wait(void);
void finale_demo(void);
void finale_end(void);
void ending_scene_00(void);
void ending_scene_01(void);
void ending_scene_02(void);

// Demos shown by finale_demo, by effectState.phase
static VoidFunc finaleDemoTable[] = {demo_00, demo_01};
// Scenes of ending_rescue, by taskSubStep
static VoidFunc endingRescueTable[] = {ending_scene_00, ending_scene_01, ending_scene_02};
// (x, y) targets of the three fairies of yousei_move
static u16 youseiTargets[][2] = {{100, 100}, {0xffec, 0x124}, {0x100, 0x14c}};
// Steps of the ending, by taskStep
static VoidFunc endingTasks[] = {ending_init, ending_rescue, ending_finale};
// Steps of the finale, by taskSubStep
static VoidFunc endingFinaleTable[] = {finale_init, finale_wait, finale_demo, finale_end};

// Restarts the encounter: state 0 and a new timer at random around timerBase, spread by timerRange.
void nextset(void) {
    u8 range = encntState.timerRange;
    encntState.state = 0;
    encntState.timer = encntState.timerBase + (Random() & (range - 1)) - ((u32)range >> 1);
}

// Starts the task chain at 9 and moves the ending phase on to 2.
void EndingFinish(void) {
    Task_Chain(9);
    taskStep = 2;
}

// Runs the step of the ending given by taskStep.
void EndingTask(void) {
    endingTasks[taskStep]();
}

// Sets up the ending: clears the screen and the objects, loads its data, creates the NPC the camera follows, the
// players' actors and a scene actor, then goes on to step 1.
void ending_init(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    SoundReq(0x80010000);
    MIi_CpuClearFast(0xc0, (void *)0x07000000, 0x400);
    MIi_CpuClearFast(0xc0, objAffineSet, 0x800);
    MIi_CpuClearFast(0, mdmaQueue, 0x200);
    cockpitState.mode = 0;
    MIi_CpuClearFast(0, hudTileMap, 0x1000);
    CockpitRequestRedraw();
    ObjWorkPoolClear();
    ObjMoveInit();
    VGroupInit();
    InitObjColor();
    MessageInitialize();
    ClearNPC();
    PlWorkClear();
    MIi_CpuClear16(0, &effectState, 0x28);
    DataLoad(8);
    em12_typeMasks[0] = 0;
    GetNPC(0x5d, 1, 0);
    npcWorks[0].entity->x.HALF.HI = 0x1f8;
    npcWorks[0].entity->y.HALF.HI = 0x1b8;
    mapState.target = npcWorks[0].entity;
    npcWorks[0].scriptArg = 6;
    ending_link_init();
    Entity *linked = GetSetWork(0x69, 4, 0);
    linked->x.HALF.HI = 0x1f8;
    linked->y.HALF.HI = 0x1f8;
    taskStep = 1;
    taskSubStep = 0;
    objMoveFunc();
    plttUploadMainPendingMask = 0;
    ComRequest(5);
    effectState.frames = 0;
}

// Lines up one actor per player and draws that of the ending player in front.
void ending_link_init(void) {
    u8 i;
    selectEndingLink();
    for (i = 0; i < gameState.playerCount; i++) {
        Entity *e = Set56_Create(i);
        u8 slot = 3 - i;
        e->spriteSettings.draw = 1;
        e->x.HALF.HI = 0x1f8 - ((gameState.playerCount - 1) << 3) + (i << 4);
        e->y.HALF.HI = 0x1d8;
        e->animationState = 0;
        e->spriteSettings.oamPriority = 2;
        e->groundFxOffsetY = 3;
        e->drawFlags.shadowMode = 1;
        e->drawFlags.sortPriority = slot;
    }
    {
        Entity *selected = playerWork[gameState.endingPlayer].entity;
        u8 prevB0 = selected->drawFlags.sortPriority;
        selected->drawFlags.sortPriority = 3;
        playerWork[0].entity->drawFlags.sortPriority = prevB0;
    }
}

// One frame of the rescue part: runs the scene of taskSubStep and updates the objects (in the first two scenes also the
// scroll and the background).
void ending_rescue(void) {
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    effectState.frames++;
    endingRescueTable[taskSubStep]();
    objMoveFunc();
    if (taskSubStep < 2) {
        ScrollMove();
        BgAnm();
        UpdateBgScreens();
    }
    VGroupManager();
    DrawEntities();
    CommFrameUpdate();
}

// Tells whether any player has key bit 0x1000 set; the scenes wait after a message while this is so.
BOOL ending_msgFinishWait(void) {
    u8 i;
    for (i = 0; i < gameState.playerCount; i++) {
        if (playerKeysPrev[i] & 0x1000) {
            return TRUE;
        }
    }
    return FALSE;
}

// The first ending scene: waits for bit 0 of area mask 0, shows three messages with surprise marks between them, places
// the two scene actors and goes on to the next scene.
void ending_scene_00(void) {
    u8 phase = effectState.phase;
    u8 i;
    Entity *actor;

    switch (phase) {
    case 0:
        if (em12_typeMasks[0] & 1) {
            effectState.phase = phase + 1;
            effectState.timer = 0x1e;
        }
        break;
    case 1:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        effectState.timer = 0x78;
        em12_typeMasks[0] |= 2;
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        MessageRequest(0x1f6);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = messageRequest.drawFlags & ~0x1f;
        break;
    case 3:
        if ((messageRequest.phase & 0x7f) != 6) {
            break;
        }
        SoundReq(0x800b01b9);
        Status_ArmIfEnabled();
        effectState.phase++;
        break;
    case 4:
        if (ending_msgFinishWait() != 0) {
            break;
        }
        npcWorks[0].scriptArg = 7;
        effectState.phase++;
        break;
    case 5:
        if (npcWorks[0].waitFlag == 0) {
            effectState.phase = phase + 1;
            effectState.timer = 0x1e;
        }
        break;
    case 6:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        effectState.timer = 0x3c;
        bikkuri();
        break;
    case 7:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        MessageRequest(0x1f8);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = messageRequest.drawFlags & ~0x1f;
        break;
    case 8:
        if ((messageRequest.phase & 0x7f) != 6) {
            break;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        break;
    case 9:
        if (ending_msgFinishWait() != 0) {
            break;
        }
        effectState.timer = 0x3c;
        effectState.phase++;
        break;
    case 10:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        effectState.timer = 0x3c;
        bikkuri();
        break;
    case 11:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        MessageRequest(0x1fa);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = messageRequest.drawFlags & ~0x1f;
        messageRequest.param = gameState.playerCount;
        break;
    case 12:
        if ((messageRequest.phase & 0x7f) != 6) {
            break;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        break;
    case 13:
        if (ending_msgFinishWait() != 0) {
            break;
        }
        effectState.timer = 0x3c;
        effectState.phase++;
        break;
    case 14:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        actor = GetSetWork(0x68, 3, 0);
        actor->x.HALF.HI = 0x1f8;
        actor->y.HALF.HI = 0x1ee;
        actor = GetSetWork(0x68, 3, 4);
        actor->x.HALF.HI = 0x1f8;
        actor->y.HALF.HI = 0x1ee;
        effectState.phase++;
        effectState.timer = 0x3c;
        SoundReq(0x80040000);
        break;
    case 15:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        effectState.timer = 0x78;
        bikkuri();
        for (i = 0; i < gameState.playerCount; i++) {
            playerWork[i].entity->animationState = 4;
        }
        break;
    case 16:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        taskSubStep++;
        effectState.phase = 0;
        em12_typeMasks[0] |= 4;
        break;
    }
}

// The second ending scene: fades to the blend colour and back, shows a message, turns player 0 about, then fades out
// and clears the objects.
void ending_scene_01(void) {
    u8 phase = effectState.phase;
    u8 i;
    switch (phase) {
    case 0:
        effectState.phase = phase + 1;
        effectState.timer = 0x3c;
        blendRequest.resetValue = 0x8877ffff;
        PaletteFade_ClearBufferFlag();
        blendRequest.blendColor = 0x1c;
        effectState.fadeStep = 0;
        SoundReq(0x1fe);
        break;
    case 1:
        if (effectState.fadeStep < 0x10) {
            if ((effectState.frames & 7) == 0) {
                effectState.fadeStep = effectState.fadeStep + 1;
            }
        } else {
            effectState.phase = phase + 1;
            effectState.timer = 0x3c;
        }
        MakeFadeBuff256(effectState.fadeStep << 4);
        title_MakeFadeBuff256(blendRequest.blendColor, effectState.fadeStep << 4);
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer == 0) {
            for (i = 0; i < gameState.playerCount; i++) {
                playerWork[i].state = 0xc;
            }
            SoundReq(0x205);
            effectState.phase++;
        }
        break;
    case 3:
        if ((em12_typeMasks[0] & 8) == 0) {
            break;
        }
        SoundReq(0x1ff);
        effectState.phase++;
        break;
    case 4:
        if (effectState.fadeStep != 0) {
            if ((effectState.frames & 7) == 0) {
                effectState.fadeStep = effectState.fadeStep - 1;
            }
        } else {
            blendRequest.resetValue = -1;
            PaletteFade_ClearBufferFlag();
            effectState.phase++;
            effectState.timer = 0x3c;
        }
        MakeFadeBuff256(effectState.fadeStep << 4);
        title_MakeFadeBuff256(blendRequest.blendColor, effectState.fadeStep << 4);
        break;
    case 5:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        effectState.timer = 0x3c;
        playerWork[0].entity->animationState = 0;
        break;
    case 6:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase = phase + 1;
        MessageRequest(0x1fc);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = messageRequest.drawFlags & ~0x1f;
        break;
    case 7:
        if ((messageRequest.phase & 0x7f) != 6) {
            break;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        break;
    case 8:
        if (ending_msgFinishWait() != 0) {
            break;
        }
        effectState.timer = 0xb4;
        effectState.phase++;
        SoundReq(0x800b0190);
        break;
    case 9:
        if (effectState.timer == 0x5a) {
            playerWork[0].entity->animationState = 2;
        } else if (effectState.timer == 0x52) {
            playerWork[0].entity->animationState = 4;
        }
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.phase++;
        effectState.timer = 0x46;
        blendRequest.resetValue = effectState.timer - 0x47;
        PaletteFade_ClearBufferFlag();
        FadeSet(1, 4);
        break;
    case 10:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        DispReset();
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        ObjWorkPoolClear();
        ObjMoveInit();
        effectState.phase = 0;
        taskSubStep++;
        break;
    }
}

// ending_scene_02 (0x02044edc): sets up the display, then fades out and hands over to the task chain.
void ending_scene_02(void) {
    u32 dispcnt;
    switch (effectState.phase) {
    case 0:
        dispcnt = *(u32 *)0x04000000;
        *(u32 *)0x04000000 = (dispcnt & 0xffcfffef) | 0x10 | 0x100000;
        CgLoad(0xd);
        DataLoad(6);
        GetSetWork(0x28, 0, 0);
        GetSetWork(0x28, 3, 0);
        displayState.displayFlags |= 0x1000;
        effectState.phase++;
        effectState.timer = 0xf0;
        FadeSet(0, 4);
        break;
    case 1:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.timer = 0x3c;
        effectState.phase = effectState.phase + 1;
        FadeSet(1, 4);
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        DispReset();
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        ObjWorkPoolClear();
        ObjMoveInit();
        dispcnt = *(u32 *)0x04000000;
        *(u32 *)0x04000000 = (dispcnt & 0xffcfffef) | 0x10;
        Task_Chain(0xa);
        break;
    }
}

// Shows a surprise mark (bikkuri, set actor 0x5a type 1) in the scene.
void bikkuri(void) {
    Entity *e = GetSetWork(0x5a, 1, 0x32);
    e->timer = 1;
    e->x.HALF.HI = 0x1f8;
    e->y.HALF.HI = 0x1a0;
}

// Runs the part of taskSubStep. Until bit 4 of area mask 0 is set, also copies one of four random palettes in every 4
// frames.
void ending_finale(void) {
    u8 *palette;
    endingFinaleTable[taskSubStep]();
    if (em12_typeMasks[0] & 0x10) {
        return;
    }
    if ((frameState.frameCount & 3) != 0) {
        return;
    }
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    palette = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x3a);
    CgPalletSet((u16 *)(palette + ((Random() & 3) << 5)), 0xf, 1);
}

// finale_init (0x020450e4): sets up the staff roll scene (palette/cg resources, the BG registers, the scene actors and
// the player's stand-in), then starts the final link wait.
void finale_init(void) {
    Entity *player;
    Entity *npc;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    soundReqBlocked = 0;
    SoundReq(0x80040000);
    DispReset();
    initializeVirtualScreenData();
    setupVirtualScreenCallback();
    ObjMoveInit();
    ObjWorkPoolClear();
    VGroupInit();
    InitObjColor();
    demoEventFlags = 0;
    MessageInitialize();
    ClearNPC();
    MIi_CpuClear16(0, &effectState, 0x28);
    PlWorkClear();
    CgLoad(0x17);
    DataLoad(2);
    displayState.bg[2].cnt = 0x841a;
    displayState.bg[3].cnt = 0x687;
    displayState.blendCnt = 0x3c66;
    displayState.blendAlpha = 0x808;
    displayState.bg[2].scrollX = 0;
    displayState.bg[2].scrollY = 0x10;
    displayState.bg[3].scrollX = 0;
    displayState.bg[3].scrollY = 0x10;
    mapState.scrollX = 0;
    mapState.scrollY = 0x10;
    npc = GetSetWork(0x5a, 2, 0);
    npc->x.HALF.HI = 0x80;
    npc->y.HALF.HI = 0xf0;
    npcWorks[1].entity = GetSetWork(0x5a, 3, 0);
    npcWorks[2].entity = GetSetWork(0x5a, 3, 1);
    npcWorks[3].entity = GetSetWork(0x5a, 3, 2);
    player = Set56_Create(0);
    player->spriteSettings.draw = 1;
    player->x.HALF.HI = 0x70;
    player->y.HALF.HI = 0x110;
    player->animationState = 0;
    player->spriteSettings.oamPriority = 2;
    player->groundFxOffsetY = 3;
    player->drawFlags.shadowMode = 1;
    player->spriteSettings.palette = gameState.endingPlayer + 7;
    player->spriteSettings.basePalette = player->spriteSettings.palette;
    GetNPC(0x5d, 0, 0);
    npc = npcWorks[0].entity;
    npc->x.HALF.HI = 0x90;
    npc->y.HALF.HI = 0x110;
    plttUploadMainPendingMask = 0;
    taskSubStep++;
    subTask_staffroll_start_finale();
    ComRequest(4);
}

// finale_wait (0x02045308): waits for the link state, then starts the staff roll fade.
void finale_wait(void) {
    if (WXC_GetStateCode() != 1) {
        return;
    }
    taskSubStep++;
    ComRequest(5);
    effectState.frames = 0;
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    FadeSet(0, 4);
    displayState.displayFlags |= 0x1c00;
}

// finale_demo (0x0204537c): per-frame update of the finale demo, with a button skip to the end.
void finale_demo(void) {
    u8 key;
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    effectState.frames++;
    finaleDemoTable[effectState.phase]();
    objMoveFunc();
    DrawEntities();
    VGroupManager();
    key = 8;
    if (CommKeyCheck(key) != 0) {
        taskSubStep++;
        blendRequest.resetValue = key - 9;
        PaletteFade_ClearBufferFlag();
        subTask_staffroll_cutout();
    }
    CommFrameUpdate();
}

// demo_00 (0x02045418): pans the camera down in the staff roll, then moves the demo to its next phase.
void demo_00(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    if ((effectState.frames & 1) == 0) {
        return;
    }
    npcWorks[0].entity->animationState = 0;
    if (mapState.scrollY < 0x7b) {
        mapState.scrollY = mapState.scrollY + 1;
        displayState.bg[3].scrollY = mapState.scrollY;
        displayState.bg[2].scrollY = displayState.bg[3].scrollY;
    } else {
        effectState.phase++;
        effectState.subPhase = 0;
        effectState.timer = 0x5a;
    }
}

// demo_01 (0x020454a8): the staff roll demo, one step per countdown of effectState.timer; each step poses the player
// and the scene actors, then the last one clears the screen buffers and starts the next scene.
void demo_01(void) {
    u8 phase = effectState.subPhase;
    switch (phase) {
    case 0:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.subPhase = phase + 1;
        effectState.timer = 0xc;
        npcWorks[0].entity->animationState = 6;
        break;
    case 1:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.subPhase = phase + 1;
        effectState.timer = 0x78;
        playerWork[0].entity->animationState = 2;
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        npcWorks[0].scriptArg = 2;
        effectState.subPhase = phase + 1;
        effectState.timer = 0x1e;
        npcWorks[0].dirArg = 0x80;
        npcWorks[0].unk_06 = 0x10;
        npcWorks[0].entity->animationState = 4;
        npcWorks[0].entity->speed = 0x80;
        break;
    case 3:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.subPhase = phase + 1;
        effectState.timer = 0xb4;
        playerWork[0].entity->animationState = 4;
        DemoLinkWalkSet(0, 0x40, 0);
        break;
    case 4:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.subPhase = phase + 1;
        effectState.timer = 0x28;
        yousei_move();
        break;
    case 5:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.subPhase = phase + 1;
        effectState.timer = 0x28;
        blendRequest.resetValue = ~0x100000;
        PaletteFade_ClearBufferFlag();
        FadeSet(1, 2);
        em12_typeMasks[0] |= 0x10;
        break;
    case 6:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        effectState.subPhase = phase + 1;
        effectState.timer = 0x78;
        GetSetWork(0x5a, 5, 0);
        SoundReq(0x800b01a0);
        break;
    case 7:
        effectState.timer--;
        if (effectState.timer == 0) {
            effectState.subPhase = phase + 1;
            effectState.timer = 0x12c;
        }
        break;
    case 8:
        effectState.timer--;
        if (effectState.timer != 0) {
            break;
        }
        MIi_CpuClearFast(0, mainPaletteBuffer, 0x280);
        MIi_CpuClearFast(0, &mainPaletteBuffer[0x150], 0x160);
        MIi_CpuClearFast(0, openingBgScreen, 0x400);
        blendRequest.resetValue = -1;
        PaletteFade_ClearBufferFlag();
        FadeSet(1, 2);
        subTask_staffroll_setFlagOff();
        effectState.subPhase = 0;
        effectState.phase = 0;
        taskSubStep++;
        break;
    }
}

// yousei_move (0x020457a8): starts the fairy movement on the three scene slots and plays sound 0x201.
void yousei_move(void) {
    ObjAnimMoveSet(npcWorks[1].entity, youseiTargets[0], 0x78);
    npcWorks[1].entity->action = 1;
    ObjAnimMoveSet(npcWorks[2].entity, youseiTargets[1], 0x78);
    npcWorks[2].entity->action = 1;
    ObjAnimMoveSet(npcWorks[3].entity, youseiTargets[2], 0x78);
    npcWorks[3].entity->action = 1;
    SoundReq(0x201);
}

// finale_end (0x0204581c): clears the screen and starts the next task chain step once the blend is idle.
void finale_end(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    SetResourceCallback(0);
    finalizeVirtualScreenData();
    ObjWorkPoolClear();
    ObjMoveInit();
    Task_Chain(6);
    ChangeSubTask(5);
}

// Steps through the players a random number of times and on to one whose ranking key is 0, but then stores player 0 as
// the ending player.
void selectEndingLink(void) {
    u8 steps = (Random() & 0xf) + 1;
    u8 index = 0;
    CalcRanking();
    while (--steps != 0) {
        index = (index + 1) % gameState.playerCount;
    }
    do {
        index = (index + 1) % gameState.playerCount;
    } while (ranking_getKey(index) != 0);
    gameState.endingPlayer = 0;
}
