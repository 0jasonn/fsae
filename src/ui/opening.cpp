// Opening task (0x02050880-0x02053428): the steps of the opening demo and of the title screen, their VRAM and palette
// callback, the mist and colour effects, the scenes of the demo and the title dialog box.

#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "engine/fade_component.h"
#include "engine/palette_buff.h"
#include "engine/misc.h"
#include "engine/display_state.h"
#include "global.h"
#include "sdk/gx/gx_vramcnt.h"
#include "sdk/gx/vrambank_api.h"
#include "engine/disp_reset.h"
#include "engine/obj_move_func.h"
#include "engine/local_player_index.h"
#include "engine/task_state.h"
#include "engine/irq.h"
#include "sdk/gx/gx.h"
#include "knife/app/knife_app.h"
#include "game/scene.h"
#include "engine/effect_state.h"
#include "engine/message_request.h"
#include "engine/blend_request.h"
#include "engine/scene_slot.h"
#include "ui/opdemo.h"
#include "knife/comm/comm.h"
#include "knife/message/lobby.h"
#include "engine/map_state.h"
#include "engine/cockpit_state.h"
#include "engine/pltt_upload_mask.h"
#include "engine/vblank_request.h"
#include "engine/player.h"
#include "engine/com_work.h"
#include "game/keyread.h"
#include "knife/comm/wirelessmanager.h"
#include "engine/multisio_save.h"
#include "engine/string16_copy.h"
#include "knife/comm/wireless_manager.h"

// Scenes of the opening demo that no header declares
void scene_03(void);
void scene_04(void);
void scene_05(void);

// Saved object mapping bits of DISPCNT; title_init stores them, OpeningTaskFinalzie puts them back.
static u32 titleSavedDispMode = 0x10;

static VoidFunc openingTaskTable[] = {op_init, op_demo, op_title};

// Where the four players go when they split apart (x, y)
static u16 opdemoPlayerTargets[][2] = {{92, 223}, {116, 223}, {140, 223}, {164, 223}};

static VoidFunc openingSceneTable[] = {op_scene_00, op_scene_01, gufu_scene_02, scene_03, scene_04, scene_05};

// Blend values (displayState.blendAlpha) of the fading mist, ended by 0xffff
static u16 mistStepTable[] = {
    0x0c0c, 0x0b0b, 0x0a0a, 0x0909, 0x0808, 0x0907, 0x0a06, 0x0b05, 0x0c04, 0x0d03, 0x0e02, 0x0f01, 0x1000, 0xffff,
};

// Script of the fairy at the end of the first scene
static u16 opdemoScript[] = {0xb, 0, 5, 0x20, 0, 0x80, 6, 9, 0, 7, 0x1e, 1, 8, 0xffff};

static VoidFunc opTitleTable[] = {
    title_init, title_wait, Scene_NoOp, title_move, title_machiuke, title_savedata, title_timeout, title_back,
};

// Where the fairies go (x, y), see fairy_set
static u16 fairyMoveTable[][2] = {
    {176, 272}, {160, 256}, {200, 248}, {96, 192}, {110, 184}, {140, 198}, {8, 16}, {40, 16}, {72, 16},
};

// Set works of the title screen, 5 bytes each (kind, two parameters, x, y), ended by kind 0
static const u8 titleSetTable[] = {0x28, 1, 0, 0, 0, 0};

// Message screen of the title dialog
static KnifeMsgScrn titleDialogData = {
    (u16 *)0x06000800, (u8 *)0x06014800, {0}, 0, 0x3040, 0x17, 0x21, 240, 1, 1, 15, {1}, 240,
};

// title_MakeFadeBuff256 (0x02050880): fades the whole palette upload buffer of the title screen towards the fade colour.
void title_MakeFadeBuff256(u32 color, u32 weight) {
    u16 *src;
    u8 i;
    u16 *dst;
    u8 n;
    u32 b;
    u32 r;
    s32 g;
    u32 c;

    src = openingBgScreen;
    dst = fadedBgScreen;
    for (i = 0; i < 0x20; i++) {
        n = 0x10;
        do {
            c = *src;
            src++;
            r = (c & 0x1f) << 3;
            c >>= 5;
            g = (c & 0x1f) << 3;
            c >>= 5;
            b = (c & 0x1f) << 3;
            r = FadeComponent(r, color, weight);
            g = FadeComponent(g, color, weight) >> 11;
            b = FadeComponent(b, color, weight);
            r >>= 11;
            b >>= 11;
            *dst = (g << 5) | r | (b << 10);
            dst++;
        } while (--n);
    }
}

// Makes the resource callback upload the faded copy of the extended palette.
void PaletteFade_ClearBufferFlag(void) {
    paletteFade.bufferSelect = 0;
}

// Applies the fade level taken from bg[3].scrollY of the display block (displayStateLatched), blends and uploads the palette
// buffer.
void title_resourceCtrlCallback(DISP_CTRL_ *ctrl) {
    u16 fadeLevel = ctrl->bg[3].scrollY;
    if (fadeLevel > 0xc0) {
        fadeLevel = 0xc0;
    }
    fadeLevel &= 0xfff8;
    if (paletteFade.fadeLevel != fadeLevel) {
        refreshVirtualScreenData(fadeLevel << 8, fadeLevel << 8, (0x100 - fadeLevel) << 8);
        if (fadeLevel != 0) {
            refreshVirtualScreenData(0, 0x10000, fadeLevel << 8);
        }
        paletteFade.fadeLevel = fadeLevel;
    }
    if (blendRequest.blendEnabled != 0 || paletteFade.fadeActive != 0) {
        switch (blendRequest.blendMode) {
            case 0:
            case 2:
            case 4:
            case 5:
                title_MakeFadeBuff256(blendRequest.blendColor, blendRequest.blendWeight);
                break;
            case 1:
            case 3:
                title_MakeFadeBuff256(blendRequest.blendColor, 0x100 - blendRequest.blendWeight);
                break;
        }
    }
    paletteFade.fadeActive = blendRequest.blendEnabled;
    GX_ResetBankForBGExtPltt();
    GX_TrySetBankForLCDC(0x20);
    GX_TrySetBankForLCDC(0x40);
    MIi_CpuCopyFast(paletteFade.bufferSelect != 0 ? openingBgScreen : fadedBgScreen, (void *)0x06896000, 0x400);
    GX_SetBankForBGExtPltt(0x60);
}

// Installs the palette callback of the opening and loads its extended palette into both buffers.
void setupVirtualScreenCallback(void) {
    s32 copySize;
    void *copySource;
    SetResourceCallback((void *)title_resourceCtrlCallback);
    paletteFade.fadeLevel = 0xffff;
    GX_ResetBankForOBJExtPltt();
    copySource = KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &copySize, 0x3b);
    MIi_CpuCopyFast(copySource, openingBgScreen, copySize);
    MIi_CpuCopyFast(copySource, fadedBgScreen, copySize);
    paletteFade.bufferSelect = 1;
    paletteFade.fadeActive = 0;
}

// OpeningTaskFinalzie() (0x02050ac4): ends the opening task: restores the OBJ VRAM mapping bits of DISPCNT (0x300010)
// that title_init saved in titleSavedDispMode, then releases the opening's VRAM and virtual screen.
// The ROM loads the saved word's address before materialising the register address: that only comes out with copy
// propagation off for the local (mwcc otherwise folds `mode` into the expression and schedules the register first).
#pragma push
#pragma opt_propagation off
void OpeningTaskFinalzie(void) {
    u32 mode = titleSavedDispMode;

    *(volatile u32 *)0x04000000 = (*(volatile u32 *)0x04000000 & ~0x00300010) | mode;
    SetResourceCallback(NULL);
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    finalizeVirtualScreenData();
}
#pragma pop

// Per frame of the opening task: draws a random number, runs the current step and updates the mist.
void OpeningTask(void) {
    Random();
    openingTaskTable[taskStep]();
    mist_effect();
}

// Returns 0 while an object of the opening logo of type 5 ("you") is alive, else 1.
s32 OpeningTaskCanPrepareFinalize(void) {
    EntityNode *head;
    EntityNode *node;
    for (head = objListHeads; head < objListHeads + 8; head++) {
        node = head->next;
        if (node != head) {
            do {
                if (((Entity *)node)->objKind == 6 && ((Entity *)node)->objId == 0x28 && ((Entity *)node)->type == 5) {
                    return 0;
                }
                node = node->next;
            } while (node != head);
        }
    }
    return 1;
}

// Marks type-0 tagged entities as subtimer 1, then deletes the type-5 tagged ones.
void OpeningTaskPrepareFinalize(void) {
    EntityNode *head;
    EntityNode *node;
    for (head = objListHeads; head < objListHeads + 8; head++) {
        node = head->next;
        if (node != head) {
            do {
                if (((Entity *)node)->objKind == 6 && ((Entity *)node)->objId == 0x28 && ((Entity *)node)->type == 0) {
                    ((Entity *)node)->subtimer = 1;
                    break;
                }
                node = node->next;
            } while (node != head);
        }
    }
    {
        EntityNode *head2;
        EntityNode *node2;
        EntityNode *prevNode;
        for (head2 = objListHeads; head2 < objListHeads + 8; head2++) {
            node2 = head2->next;
            if (node2 != head2) {
                do {
                    if (((Entity *)node2)->objKind == 6 && ((Entity *)node2)->objId == 0x28 && ((Entity *)node2)->type == 5) {
                        prevNode = node2->prev;
                        PutObjWork((Entity *)node2);
                        node2 = prevNode;
                    }
                    node2 = node2->next;
                } while (node2 != head2);
            }
        }
    }
}

// First step of the opening: waits for the fade, resets display, sound and objects, loads the first scene, sets up the
// backgrounds and fades in; goes straight to the title when taskSubStep asks to skip the demo.
void op_init(void) {
    u32 bankValue = 0x80010000;
    s32 slotIndex;
    s32 setupIndexA;
    s32 setupIndexB;
    s32 zero = 0;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    if (previousTaskId != 0) {
        GX_DispOff();
    }
    soundReqBlocked = 0;
    SoundReq(bankValue);
    SoundReq(0x800b01ad);
    DispReset();
    ZeldaFadeFinish();
    gameState.themeNo = 0;
    initializeVirtualScreenData();
    setupVirtualScreenCallback();
    ObjMoveInit();
    ObjWorkPoolClear();
    VGroupInit();
    InitObjColor();
    DemoBgBuffClear();
    MessageInitialize();
    ClearNPC();
    MIi_CpuClear16(0, &effectState, 0x28);
    PlWorkClear();
    PlWorkColorReset();
    slotIndex = 0x17;
    CgLoad(slotIndex);
    setupIndexA = 1;
    DataLoad(setupIndexA);
    setupIndexB = 2;
    DataLoad(setupIndexB);
    GetObjColor(0x12);
    {
        s32 valueA = setupIndexA + 0x218;
        s32 valueB = slotIndex + 0x670;
        bankValue -= 0x80000010;
        demoEventFlags = zero;
        localPlayerIndex = zero;
        cockpitState.mode = zero;
        cockpitState.bufferIndex = zero;
        displayState.bg[0].buffer = hudTileMap[0];
        displayState.bg[0].cnt = bgCntTable[0x12];
        displayState.bg[1].cnt = valueA;
        displayState.bg[2].cnt = 0x841a;
        displayState.bg[3].cnt = valueB;
        displayState.blendCnt = 0x3e66;
        displayState.blendAlpha = 0x0c0c;
        displayState.bg[0].scrollX = zero;
        displayState.bg[0].scrollY = bankValue;
        displayState.bg[1].scrollX = zero;
        displayState.bg[1].scrollY = bankValue;
        displayState.bg[2].scrollX = zero;
        displayState.bg[2].scrollY = zero;
        displayState.bg[3].scrollX = zero;
        displayState.bg[3].scrollY = 0xb0;
        mapState.scrollX = zero;
        mapState.scrollY = 0xb0;
        plttUploadMainPendingMask = zero;
    }
    displayState.displayFlags |= 0x1b00;
    CockpitRequestRedraw();
    KnifeApp_getInstance()->stageCursor = 0;
    *(volatile u32 *)0x04000000 = (*(volatile u32 *)0x04000000 & 0xffcfffef) | 0x10;
    effectState.stepTimer = 0xb4;
    effectState.stepIndex = zero;
    effectState.fadeActive = zero;
    effectState.fadeStep = zero;
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    FadeSet(setupIndexB, 4);
    blendRequest.blendColor = 0x19;
    MakeFadeBuff256(0x100);
    title_MakeFadeBuff256(blendRequest.blendColor, 0x100);
    {
        Entity *spawned = GetSetWork(0x5a, setupIndexB, zero);
        spawned->x.HALF.HI = 0x80;
        spawned->y.HALF.HI = 0xf0;
    }
    taskStep++;
    if (taskSubStep != 0) {
        op_demo_skip();
    } else {
        GX_DispOn();
    }
    *(volatile u32 *)0x04001000 |= 0x10000;
}

// Scrolls the mist layer and, after a delay, fades it with the blend values of mistStepTable; at the end switches the
// layers and sets effectState.fadeActive.
void mist_effect(void) {
    u8 stepIndex;
    u16 stepValue;
    if (effectState.fadeActive != 0) {
        return;
    }
    if ((frameState.frameCount & 3) == 0) {
        displayState.bg[1].scrollX++;
    }
    if (effectState.stepTimer != 0) {
        effectState.stepTimer--;
        return;
    }
    if ((frameState.frameCount & 7) != 0) {
        return;
    }
    stepIndex = effectState.stepIndex;
    stepValue = mistStepTable[stepIndex];
    if (stepValue != 0xffff && stepIndex != 0xff) {
        effectState.stepIndex = stepIndex + 1;
        displayState.blendAlpha = stepValue;
        return;
    }
    displayState.displayFlags &= 0xfdff;
    displayState.displayFlags |= 0x400;
    displayState.blendCnt = 0x3c64;
    displayState.blendAlpha = 0x808;
    displayState.bg[2].scrollY = mapState.scrollY;
    effectState.fadeActive = 1;
}

// Once the mist is over, puts a random palette row from the resources in place every 4 frames and applies the fade
// level to both palette buffers.
void color_control(void) {
    u8 *base;
    if (effectState.fadeActive == 0) {
        return;
    }
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    if ((frameState.frameCount & 3) == 0) {
        base = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x3a);
        CgPalletSet((u16 *)(base + ((Random() & 3) << 5)), 0xf, 1);
    }
    MakeFadeBuff256(effectState.fadeStep << 4);
    title_MakeFadeBuff256(blendRequest.blendColor, effectState.fadeStep << 4);
}

// Skips a running demo: clears the mist state, starts a fade and goes on to the title step.
void op_demo_skip(void) {
    if (taskStep != 1) {
        return;
    }
    SoundReq(0x80010000);
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    effectState.stepTimer = 0;
    effectState.stepIndex = 0xff;
    taskStep = 2;
    taskSubStep = 0;
    SetCgColor(0, 0x6739);
    FadeSet(3, 0x20);
}

// TRUE once the opening task has reached the title step.
s32 is_op_demo_end(void) {
    return taskStep == 2;
}

// Demo step of the opening: runs the current scene, moves and draws the objects and applies the colour effects.
void op_demo(void) {
    openingSceneTable[taskSubStep]();
    objMoveFunc();
    DrawEntities();
    VGroupManager();
    color_control();
}

// The scenes of the opening demo, run by op_demo from openingSceneTable, with the fairy, scroll and title helpers.

// scene_00() (0x0205114c, op_scene_00): the opening's first scene: the fairy and Link enter, the dialog lines are
// requested one after the other (each waits for the message window and arms the status display), then the NPC script runs
// and the scene fades out.
void op_scene_00(void) {
    Entity *e;

    switch (effectState.phase) {
    case 0:
        GX_DispOn();
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        e = Set56_Create(0);
        e->spriteSettings.draw = 1;
        e->x.HALF.HI = 0x70;
        e->y.HALF.HI = 0x1a0;
        e->animationState = 0;
        e->spriteSettings.oamPriority = 2;
        e->groundFxOffsetY = 3;
        e->drawFlags.shadowMode = 1;
        GetNPC(0x5d, 0, 0);
        e = npcWorks[0].entity;
        e->x.HALF.HI = 0x90;
        e->y.HALF.HI = 0x198;
        effectState.phase++;
        return;
    case 1:
        if (effectState.stepTimer != 0) {
            return;
        }
        DemoLinkWalkSet(0, 0x68, 0);
        npcWorks[0].scriptArg = 2;
        npcWorks[0].dirArg = 0xe0;
        npcWorks[0].unk_06 = 0;
        npcWorks[0].entity->animationState = 0;
        npcWorks[0].entity->speed = 0x80;
        effectState.phase++;
        return;
    case 2:
        if (npcWorks[0].waitFlag == 0) {
            effectState.timer = 0x3c;
            effectState.phase++;
        }
        return;
    case 3:
        if (effectState.fadeActive == 0) {
            return;
        }
        if (effectState.timer == 8) {
            npcWorks[0].entity->animationState = 6;
        }
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(1);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        npcWorks[0].entity->animationState = 4;
        effectState.phase++;
        return;
    case 4:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        DemoLinkWalkSet(0, 0x10, 0);
        effectState.timer = 0x10;
        return;
    case 5:
        effectState.timer--;
        if (effectState.timer == 0) {
            effectState.phase++;
        }
        return;
    case 6:
        effectState.timer = 0x3c;
        effectState.phase++;
        npcWorks[0].entity->animationState = 6;
        playerWork[0].entity->animationState = 2;
        MessageRequest(2);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        return;
    case 7:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        effectState.timer = 0x10;
        return;
    case 8:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(3);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        SoundReq(0x80040008);
        effectState.phase++;
        return;
    case 9:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        DemoLinkWalkSet(0, 0x10, 0);
        playerWork[0].state = 8;
        playerWork[0].entity->animationState = 0;
        ScriptJump(&npcWorks[0], opdemoScript);
        return;
    case 10:
        if (ScriptMove(&npcWorks[0]) == 0) {
            return;
        }
        effectState.phase = 0;
        taskSubStep++;
        blendRequest.blendColor = 0;
        blendRequest.resetValue = 0x20fff0;
        PaletteFade_ClearBufferFlag();
        return;
    }
}

// Second opening scene: the mist darkens, the characters look around, an object drops in, the view scrolls up, three
// white flashes follow, then a message, and the view scrolls down into the next scene.
void op_scene_01(void) {
    switch (effectState.phase) {
        case 0:
            if ((frameState.frameCount & 0x1f) != 0) {
                return;
            }
            if (effectState.fadeStep < 7) {
                effectState.fadeStep++;
                return;
            }
            effectState.phase++;
            effectState.timer = 0x78;
            SoundReq(0x203);
            return;
        case 1:
            if ((frameState.frameCount & 0xf) == 0) {
                npcWorks[0].entity->animationState = (u8)((Random() & 3) << 1);
                playerWork[0].entity->animationState = (u8)((Random() & 3) << 1);
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                Entity *spawned;
                effectState.phase++;
                SoundReq(0x1ae);
                spawned = GetSetWork(0x62, 0, 0);
                spawned->x.HALF.HI = 0xa0;
                spawned->y.HALF.HI = 4;
            }
            return;
        case 2:
            if (npcWorks[0].entity != NULL && (frameState.frameCount & 0xf) == 0) {
                npcWorks[0].entity->animationState = (u8)((Random() & 3) << 1);
                playerWork[0].entity->animationState = (u8)((Random() & 3) << 1);
            }
            if (effectState.subState == 1) {
                PutNPC(0);
                effectState.subState = 0;
                return;
            }
            if (effectState.subState != 2) {
                return;
            }
            {
                Entity *spawned = GetSetWork(0x5a, 1, 0x14);
                spawned->x.HALF.HI = playerWork[0].entity->x.HALF.HI - 8;
                spawned->y.HALF.HI = playerWork[0].entity->y.HALF.HI - 0x10;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            DemoLinkWalkSet(0, 0x10, 0x10);
            playerWork[0].entity->animationState = 0;
            return;
        case 3:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                effectState.phase++;
            }
            return;
        case 4:
            if (mapState.scrollY > 0x10) {
                mapState.scrollY -= 8;
                displayState.bg[3].scrollY = mapState.scrollY;
                displayState.bg[2].scrollY = displayState.bg[3].scrollY;
                return;
            }
            mapState.scrollY = 0x10;
            displayState.bg[3].scrollY = 0x10;
            effectState.phase++;
            effectState.timer = 0x28;
            displayState.bg[2].scrollY = 0x10;
            SoundReq(0x1af);
            return;
        case 5:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                gufu_flash();
            }
            return;
        case 6:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                gufu_flash();
            }
            return;
        case 7:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                gufu_flash();
            }
            return;
        case 8:
            if (blendRequest.blendEnabled != 0) {
                return;
            }
            blendRequest.blendColor = 0;
            blendRequest.resetValue = 0x20fff0;
            PaletteFade_ClearBufferFlag();
            if ((frameState.frameCount & 7) != 0) {
                return;
            }
            if (effectState.fadeStep < 7) {
                effectState.fadeStep++;
                return;
            }
            effectState.phase++;
            MessageRequest(4);
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
            return;
        case 9:
            if ((messageRequest.phase & 0x7f) != 6) {
                return;
            }
            Status_ArmIfEnabled();
            effectState.phase++;
            effectState.sceneFlag = 1;
            SoundReq(0x1fa);
            return;
        case 10:
            opdemo_scroll();
            return;
        case 11:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            if (mapState.scrollY < 0x88) {
                mapState.scrollY++;
                displayState.bg[3].scrollY = mapState.scrollY;
                displayState.bg[2].scrollY = displayState.bg[3].scrollY;
            } else {
                mapState.scrollY = 0x88;
                taskSubStep++;
                effectState.phase = 4;
                effectState.timer = 0x28;
            }
            return;
        default:
            return;
    }
}

// White flash with its sound, then on to the next step of the scene after 20 frames.
void gufu_flash(void) {
    effectState.timer = 0x14;
    effectState.phase++;
    effectState.fadeStep = 0;
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    FadeSet(2, 8);
    SoundReq(0x1f9);
}

// gufu_scene_02 (0x02051994): opening scene 2 (the Gufu / fairy dialog): waits, asks for the two messages, arms the
// status display and fades out into the next scene.
void gufu_scene_02(void) {
    switch (effectState.phase) {
    case 4:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(5);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        effectState.phase++;
        return;
    case 5:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.phase++;
        effectState.timer = 0x3c;
        effectState.sceneFlag = 2;
        return;
    case 6:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        MessageRequest(6);
        messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
        messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
        effectState.phase++;
        return;
    case 7:
        if ((messageRequest.phase & 0x7f) != 6) {
            return;
        }
        Status_ArmIfEnabled();
        effectState.sceneFlag = 3;
        effectState.phase++;
        SoundReq(0x203);
        return;
    case 8:
        if (effectState.sceneFlag != 0) {
            return;
        }
        effectState.phase = 0;
        taskSubStep++;
        effectState.timer = 0x1e;
        return;
    }
}

// Fourth opening scene: waits, scrolls with the player, spawns an effect, fades down and asks the message box to close.
void scene_03(void) {
    switch (effectState.phase) {
        case 0:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                effectState.phase++;
                effectState.sceneFlag = 4;
            }
            break;
        case 1:
            mapState.target = playerWork[0].entity;
            effectState.timer = 0x78;
            break;
        case 2:
            opdemo_scroll();
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.sceneFlag = 5;
            {
                Entity *fx = GetSetWork(0x5a, 1, 0x14);
                fx->x.HALF.HI = playerWork[0].entity->x.HALF.HI - 8;
                fx->y.HALF.HI = playerWork[0].entity->y.HALF.HI - 8;
            }
            DemoLinkWalkSet(0, 8, 8);
            playerWork[0].state = 8;
            break;
        case 3:
            opdemo_scroll();
            effectState.timer = 0xb4;
            break;
        case 4:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                effectState.phase++;
            }
            break;
        case 5:
            if ((frameState.frameCount & 3) != 0) {
                return;
            }
            if (effectState.fadeStep < 0x10) {
                blendRequest.resetValue = -1;
                effectState.fadeStep++;
                return;
            }
            effectState.phase++;
            effectState.timer = 0x5a;
            Status_ArmIfEnabled();
            SoundReq(0x80040000);
            break;
        case 6: {
            u8 counter;
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            counter = taskSubStep;
            taskSubStep = counter + 1;
            effectState.phase = 0;
        }
        default:
            break;
    }
}

// Closes the shown message; once it is gone and the timer has run out, goes to the next step and has the fairy in slot
// say message effectId. Returns 1 then, 0 while waiting.
int fairy_talkmove(u8 slot, u16 effectId) {
    u8 mode = messageRequest.phase & 0x7f;
    if (mode == 6) {
        Status_ArmIfEnabled();
    }
    mode = messageRequest.phase & 0x7f;
    if (mode == 0) {
        effectState.activeSlot = 0xff;
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_talkset(slot, effectId);
            return 1;
        }
    }
    return 0;
}

// Fifth opening scene: the mist clears, three fairies appear, the view scrolls down and the fairies move and talk in
// turn.
void scene_04(void) {
    switch (effectState.phase) {
        case 0:
            mapState.scrollY = 0x10;
            displayState.bg[3].scrollY = 0x10;
            displayState.bg[2].scrollY = 0x10;
            SoundReq(0x800b01ad);
            effectState.phase++;
            return;
        case 1:
            if ((frameState.frameCount & 0x1f) != 0) {
                return;
            }
            effectState.fadeStep--;
            if (effectState.fadeStep != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x78;
            npcWorks[0].entity = GetSetWork(0x5a, 0, 0);
            npcWorks[1].entity = GetSetWork(0x5a, 0, 1);
            npcWorks[2].entity = GetSetWork(0x5a, 0, 2);
            SoundReq(0x201);
            return;
        case 2:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            MessageRequest(8);
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
            effectState.phase++;
            return;
        case 3:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            mapState.scrollY++;
            displayState.bg[3].scrollY = mapState.scrollY;
            displayState.bg[2].scrollY = displayState.bg[3].scrollY;
            if (mapState.scrollY < 0x88) {
                return;
            }
            MessageRequest(9);
            messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
            messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
            effectState.phase++;
            return;
        case 4:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            mapState.scrollY++;
            displayState.bg[3].scrollY = mapState.scrollY;
            displayState.bg[2].scrollY = displayState.bg[3].scrollY;
            if (mapState.scrollY < 0xa0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_set(1, 0, 0x78);
            return;
        case 5:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_set(0, 1, 0x78);
            return;
        case 6:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0xb4;
            fairy_set(2, 2, 0x78);
            return;
        case 7:
            if (effectState.timer == 0x3c) {
                Status_ArmIfEnabled();
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            playerWork[0].state = 0xa;
            return;
        case 8:
            if (effectState.timer == 0x1e) {
                playerWork[0].entity->animationState = 0;
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_talkset(0, 0xa);
            return;
        case 9:
            fairy_talkmove(1, 0xb);
            return;
        case 10:
            fairy_talkmove(2, 0xc);
            return;
        case 11:
            fairy_talkmove(0, 0xd);
            return;
        case 12:
            if ((messageRequest.phase & 0x7f) != 6) {
                return;
            }
            Status_ArmIfEnabled();
            effectState.activeSlot = 0xff;
            playerWork[0].state = 0xb;
            fairy_set(0, 3, 0x3c);
            fairy_set(1, 4, 0x3c);
            fairy_set(2, 5, 0x3c);
            SoundReq(0x201);
            effectState.phase++;
            return;
        case 13:
            opdemo_scroll();
            if ((demoEventFlags & 4) == 0) {
                return;
            }
            effectState.phase = 0;
            effectState.timer = 0x78;
            taskSubStep++;
            return;
        default:
            return;
    }
}

// Moves the four players to their target positions over 0x78 frames and plays sound 0x205 (bunshin = a second self).
void bunshin_set(void) {
    u8 i;
    demoEventFlags |= 8;
    i = 0;
    do {
        ObjAnimMoveSet(playerWork[i].entity, opdemoPlayerTargets[i], 0x78);
        i++;
    } while (i < 4);
    SoundReq(0x205);
}

// Sixth opening scene: the other three Links appear, they split apart, the fairies talk, the view scrolls up and the
// opening goes on to the title step.
void scene_05(void) {
    switch (effectState.phase) {
        case 0:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            Set56_Create(1);
            Set56_Create(2);
            Set56_Create(3);
            playerWork[1].state = 0xb;
            playerWork[2].state = 0xb;
            playerWork[3].state = 0xb;
            return;
        case 1:
            blendRequest.resetValue = 0xf877ffff;
            blendRequest.blendColor = 0x1c;
            effectState.phase++;
            SoundReq(0x1fe);
            return;
        case 2:
            if (effectState.fadeStep < 0x10) {
                if ((frameState.frameCount & 7) == 0) {
                    effectState.fadeStep++;
                }
                return;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            return;
        case 3:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0xf0;
            bunshin_set();
            return;
        case 4:
            if (effectState.timer == 0x78) {
                SoundReq(0x208);
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            SoundReq(0x1ff);
            return;
        case 5:
            if (effectState.fadeStep != 0) {
                if ((frameState.frameCount & 7) == 0) {
                    effectState.fadeStep--;
                }
                return;
            }
            effectState.phase++;
            effectState.timer = 0x78;
            SoundReq(0x1fd);
            return;
        case 6:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x3c;
            demoEventFlags |= 0x10;
            SoundReq(0x222);
            SoundReq(0x800b01b0);
            return;
        case 7:
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            effectState.phase++;
            effectState.timer = 0x1e;
            fairy_talkset(0, 0xe);
            return;
        case 8:
            fairy_talkmove(1, 0xf);
            return;
        case 9:
            fairy_talkmove(2, 0x10);
            return;
        case 10:
            fairy_talkmove(0, 0x11);
            return;
        case 11:
            fairy_talkmove(1, 0x12);
            return;
        case 12:
            if ((messageRequest.phase & 0x7f) != 6) {
                return;
            }
            Status_ArmIfEnabled();
            effectState.activeSlot = 0xff;
            effectState.phase++;
            effectState.timer = 0x78;
            demoEventFlags |= 0x20;
            SoundReq(0x80040000);
            return;
        case 13:
            if ((frameState.frameCount & 1) == 0) {
                return;
            }
            if (mapState.scrollY > 0x5b) {
                mapState.scrollY--;
                displayState.bg[3].scrollY = mapState.scrollY;
                displayState.bg[2].scrollY = displayState.bg[3].scrollY;
                return;
            }
            SoundReq(0x1b1);
            effectState.phase++;
            effectState.timer = 0x1a4;
            return;
        case 14:
            if (effectState.timer == 0x3c) {
                SoundReq(0x201);
                fairy_set(0, 6, 0x28);
                fairy_set(1, 7, 0x28);
                fairy_set(2, 8, 0x28);
            }
            effectState.timer = effectState.timer - 1;
            if (effectState.timer != 0) {
                return;
            }
            blendRequest.resetValue = -1;
            PaletteFade_ClearBufferFlag();
            SetCgColor(0, 0x6739);
            effectState.stepTimer = 0;
            effectState.stepIndex = 0xff;
            taskStep = 2;
            taskSubStep = 0;
            keysPressed &= 0xfff7;
            return;
        default:
            return;
    }
}

// Sends the fairy in npc slot to entry index of fairyMoveTable (flags is the duration in frames) and plays sound 0x201.
void fairy_set(u8 slot, u8 index, u8 flags) {
    ObjAnimMoveSet(npcWorks[slot].entity, fairyMoveTable[index], flags);
    npcWorks[slot].entity->action = 1;
    SoundReq(0x201);
}

// Has the fairy in npc slot say message effectId and starts its talk action.
void fairy_talkset(u8 slot, u16 effectId) {
    MessageRequest(effectId);
    messageRequest.originBits = (messageRequest.originBits & ~0x1f) | 1;
    messageRequest.drawFlags = (messageRequest.drawFlags & ~0x1f) | 0x10;
    effectState.activeSlot = slot;
    npcWorks[slot].entity->action = 3;
}

// Scrolls BG 2 and BG 3 by one pixel towards the camera target, keeping the vertical scroll in 0..0xa0.
void opdemo_scroll(void) {
    s32 desired;
    s32 next;
    if (mapState.target == NULL) {
        return;
    }
    desired = (s16)(mapState.target->y.HALF.HI - 0x60);
    if (desired < 0) {
        desired = 0;
    }
    if (desired > 0xa0) {
        desired = 0xa0;
    }
    if (mapState.scrollY != desired) {
        if (mapState.scrollY < desired) {
            next = mapState.scrollY + 1;
        } else {
            next = mapState.scrollY - 1;
        }
        mapState.scrollY = next;
    }
    displayState.bg[3].scrollY = mapState.scrollY;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
}

// Title step of the opening: runs the current title sub step (opTitleTable), then moves and draws the objects.
void op_title(void) {
    effectState.progress = opTitleState & 0xf;
    opTitleTable[taskSubStep]();
    objMoveFunc();
    DrawEntities();
}

// Title screen: the sub steps of the title step of the opening task, and the title dialog box.

// title_init() (0x020527f0): sets up the title screen once the previous fade has finished: clears the display shadow,
// OAM and VRAM areas, loads the title graphics and colors, configures the BG layers and starts the effect state.
void title_init(void) {
    volatile u32 *dispcnt = (volatile u32 *)0x04000000;
    u8 zero = 0;
    u32 loadSlot;

    if (blendRequest.blendEnabled != 0) {
        return;
    }
    GX_DispOff();
    *dispcnt = ConvertDispCntToTWL(zero, *dispcnt);
    displayState.displayFlags = 0x40;
    MIi_CpuClearFast(0xc0, (void *)0x07000000, 0x400);
    MIi_CpuClearFast(0xc0, objAffineSet, 0x800);
    MIi_CpuClearFast(zero, mdmaQueue, 0x200);
    frameReady = zero;
    drawBufferIndex = zero;
    mdmaQueueWritePtr = (u32)mdmaQueue;
    mdmaQueueEnd = (u32)(mdmaQueue + 0x100);
    objOamWritePtr = (u32)objAffineSet;
    MessageInitialize();
    ObjWorkPoolClear();
    ObjMoveInit();
    MIi_CpuClearFast(zero, (void *)0x0601c000, 0x200);
    MIi_CpuClearFast(zero, (void *)0x06000800, 0x800);
    CgLoad(5);
    loadSlot = 3;
    DataLoad(loadSlot);
    plttUploadMainPendingMask = zero;
    SetCgColor(zero, 0x6739);
    displayState.blendCnt = 0x3c64;
    displayState.bg[0].scrollY = zero;
    displayState.bg[0].cnt = 0x114;
    displayState.bg[0].buffer = hudTileMap;
    displayState.bg[1].scrollX = 0xfff8;
    displayState.bg[1].scrollY = 0xfff0;
    displayState.bg[1].cnt = 0x220 - loadSlot;
    displayState.bg[2].scrollX = zero;
    displayState.bg[2].scrollY = 0x5b;
    displayState.bg[3].scrollX = zero;
    displayState.bg[3].scrollY = 0x5b;
    mapState.scrollX = zero;
    mapState.scrollY = 0x5b;
    SetTblSetWorks(titleSetTable);
    titleSavedDispMode = *dispcnt & 0x300010;
    *dispcnt = (*dispcnt & 0xffcfffef) | 0x100010;
    effectState.messageIndex = zero;
    taskSubStep++;
    effectState.timer = 4;
}

// Title sub step: after the timer, turns the display on and fades in.
void title_wait(void) {
    effectState.timer = effectState.timer - 1;
    if (effectState.timer != 0) {
        return;
    }
    displayState.displayFlags = 0x1f40;
    GX_DispOn();
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    FadeSet(2, 8);
    taskSubStep++;
}

// Empty title sub step.
void Scene_NoOp(void) {
}

// Title sub step that only fetches the wireless manager and the application instance.
void title_move(void) {
    Knife_Comm_WirelessManager_getInstance();
    KnifeApp_getInstance();
}

// title_machiuke_joy (0x02052a80): per-frame key update of the waiting screen. For each of the four players it takes
// the key word from the exchange work (stride 0x34, 0xffff = no data), derives the newly pressed keys against the
// previous frame and remembers the word. Without a wireless session player 0's key word comes from keysHeld.
void title_machiuke_joy(void) {
    void *app;
    u16 i;
    Knife_Comm_WirelessManager_getInstance();
    app = KnifeApp_getInstance();
    for (i = 0; i < 4; i++) {
        u16 key = comWork.recv[i].keys;
        if (key != 0xffff) {
            playerKeys[i] = key & ~((u16 *)playerKeysPrev)[i];
        } else {
            playerKeys[i] = 0;
        }
        ((u16 *)playerKeysPrev)[i] = key;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        playerKeys[0] = keysHeld;
        comWork.recv[0].keys = keysHeld;
    }
    comWork.send.keys = keysHeld;
}

// Connection data sent to the parent with Knife::Comm::WirelessManager::connect (0x34 bytes are sent; the name, the
// packed status bits and the rupee value are the start of the member record that ends up in comWork.recv[]).
typedef struct TitleConnectInfo {
    /* 00 */ u16 name[8];
    /* 10 */ ComPacketBits bits;
    /* 14 */ u32 value;
} TitleConnectInfo;

// The save index is read through a cast pointer: mwcc then reloads it after every store into the (address-taken)
// connect data, as the original does; a plain multiSioSelect.index is loaded once.
#define SELECTED_ENTRY (saveSlots[((MultiSioSelect *)&multiSioSelect)->index])

// title_machiuke() (0x02052b3c): the title screen waiting for the other players. B leaves the screen (after a short
// guard time following a held A or B). Offline, once the link has been up for two seconds A or START starts the game.
// Online, the wireless manager is shut down on leaving, reset when it reports an error, connects to the first parent
// found while scanning (state 5) and once connected (states 8 and 11) A or START starts the game.
void title_machiuke(void) {
    TitleConnectInfo info;
    void *manager;
    void *app;
    s32 state;
    s32 parentCount;
    s32 i;
    void *parent;

    parentCount = 0; // also the 0 every exit path below stores (the original reuses it)
    manager = Knife_Comm_WirelessManager_getInstance();
    app = KnifeApp_getInstance();
    if (effectState.timer != 0) {
        effectState.timer--;
    }
    if (keysHeld & 9) {
        effectState.timer = 4;
    }
    if (!KnifeApp_isWirelessMode(app)) {
        if (effectState.timer == 0 && (keysPressed & 2)) {
            taskSubStep--;
            MachiukeStop();
            MakeFadeBuff256(parentCount);
            title_MakeFadeBuff256(blendRequest.blendColor, parentCount);
            blendRequest.resetValue = parentCount - 1;
            PaletteFade_ClearBufferFlag();
            effectState.messageIndex = parentCount;
            return;
        }
        if (ComGetStatus() & 0x40) {
            if (++effectState.frames <= 0x78) {
                return;
            }
            effectState.progress |= 0x80;
            title_machiuke_joy();
            if (playerKeys[0] & 9) {
                effectState.phase = parentCount;
                taskSubStep++;
                gameState.playerCount = CountBits(ComGetStatus() & 0xf);
                ComFinishNoResult();
                blendRequest.resetValue = parentCount - 1;
                PaletteFade_ClearBufferFlag();
                FadeSet(3, 8);
                SoundReq(0x80040000);
            }
            playerKeys[0] = parentCount;
        } else {
            effectState.progress &= 0x7f;
            effectState.frames = parentCount;
        }
        return;
    }
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    if (Knife_Comm_WirelessManager_isCallPending(manager)) {
        return;
    }
    if (state == 2) {
        Knife_Comm_WirelessManager_turnOff(manager);
        while (state != 0) {
            OS_WaitVBlankIntr();
            Knife_Comm_WirelessManager_update(manager);
            state = ((Knife::Comm::WirelessManager *)(manager))->getState();
        }
        taskSubStep--;
        MachiukeStop();
        MakeFadeBuff256(parentCount);
        title_MakeFadeBuff256(blendRequest.blendColor, parentCount);
        blendRequest.resetValue = parentCount - 1;
        PaletteFade_ClearBufferFlag();
        effectState.messageIndex = parentCount;
    } else if (state == 0xe || state == 0xf) {
        Knife_Comm_WirelessManager_reset(manager);
    } else if (state == 5) {
        parentCount = Knife_Comm_WirelessManager_getMaxParents(manager);
        for (i = 0; i < parentCount; i++) {
            parent = (void *)((Knife::Comm::WirelessManager *)(manager))->getScanResult(i);
            if (parent != NULL) {
                Knife_Comm_WirelessManager_reset(manager);
                while (state != 2) {
                    OS_WaitVBlankIntr();
                    Knife_Comm_WirelessManager_update(manager);
                    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
                }
                Str_CopyWide(info.name, SELECTED_ENTRY.str08);
                info.bits.playerColor = 0;
                info.bits.daikaitengiri = (SELECTED_ENTRY.word00 & 2) != 0;
                info.bits.mastersword = (SELECTED_ENTRY.word00 & 1) != 0;
                info.bits.kazenosinden = (SELECTED_ENTRY.word00 & 0x200) != 0;
                info.bits.tokinoshinden = (SELECTED_ENTRY.word00 & 0x400) != 0;
                info.bits.shuurenjo = (SELECTED_ENTRY.word00 & 0x1000) != 0;
                info.bits.moriKey = SELECTED_ENTRY.b05 >> 2;
                info.bits.iceKey = SELECTED_ENTRY.b05;
                info.bits.fireKey = SELECTED_ENTRY.b05 >> 4;
                info.bits.medalValue = SELECTED_ENTRY.h06;
                info.value = SELECTED_ENTRY.w18;
                info.bits.b30 = 0;
                info.bits.stageProgress = SELECTED_ENTRY.b48;
                if (!((Knife::Comm::WirelessManager *)(manager))->connect((const Knife::Comm::ParentInfo *)parent, 0x34, &info)) {
                    SoundReq(0x40);
                } else {
                    SoundReq(0x3e);
                }
                return;
            }
        }
        if (effectState.timer == 0 && (keysPressed & 2)) {
            Knife_Comm_WirelessManager_reset(manager);
        }
    } else if (state == 8 || state == 0xb) {
        if (effectState.timer == 0 && (keysPressed & 2)) {
            Knife_Comm_WirelessManager_reset(manager);
            return;
        }
        if (ComGetStatus() & 0x40) {
            if (++effectState.frames <= 0x78) {
                return;
            }
            effectState.progress |= 0x80;
            title_machiuke_joy();
            if (playerKeys[0] & 9) {
                effectState.phase = 0;
                taskSubStep++;
                if (state == 8) {
                    Knife_Comm_WirelessManager_setEntry(manager, FALSE);
                }
                gameState.playerCount = CountBits(ComGetStatus() & 0xf);
                ComFinishNoResult();
                blendRequest.resetValue = -1;
                PaletteFade_ClearBufferFlag();
                FadeSet(3, 8);
                SoundReq(0x80040000);
            }
            playerKeys[0] = parentCount;
        } else {
            effectState.progress &= 0x7f;
            effectState.frames = parentCount;
        }
    }
}

// title_savedata (0x02053114): title screen step for the save data / player check. When the blend request is idle and
// the effect state is 2 it resets the display, finalizes the opening task and, if the players' key group nibbles
// (high nibble of each game slot's byte 4; 0xf0 = none) disagree, chains task 8.
void title_savedata(void) {
    u8 mode;
    u8 firstKey;
    u8 i;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    comWork.send.keys = 8;
    mode = effectState.phase;
    switch (mode) {
        case 0:
        case 1:
            return;
        case 2:
            break;
        default:
            return;
    }
    DispReset();
    OpeningTaskFinalzie();
    firstKey = gameState.slots[0].unk_04 & 0xf0;
    if (firstKey == 0xf0) {
        return;
    }
    for (i = 1; i < gameState.playerCount; i++) {
        int key = gameState.slots[i].unk_04 & 0xf0;
        if (key != 0xf0 && firstKey != key) {
            Task_Chain(8);
            return;
        }
    }
}

// Title sub step after the title has timed out: after the fade, resets the display, ends the opening task and starts
// task 7.
void title_timeout(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    OpeningTaskFinalzie();
    Task_Chain(7);
}

// Title sub step on leaving: after the fade, resets the display and objects and ends the opening task.
void title_back(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjMoveInit();
    ObjWorkPoolClear();
    OpeningTaskFinalzie();
}

// Shows the text index as the title dialog on BG 0: removes the old one, renders the message screen, takes its
// rectangle and queues its characters.
void knife_title_dialogDisp(s32 index) {
    displayState.bg[0].scrollY = 0;
    knife_title_dialogDelete();
    titleDialogData.appWork = &KnifeApp_getInstance()->screenTokenizer;
    titleDialogData.charBase = titleDialogBuffer;
    titleDialogData.screenBuffer = (u16 *)hudTileMap[cockpitState.bufferIndex];
    MIi_CpuClear32(0, hudTileMap[0], 0x800);
    MIi_CpuClear32(0, hudTileMap[1], 0x800);
    knife_MakeMsgScreen((u16)index, &titleDialogData);
    getDialogXYZWH(&paletteFade.dialogX, &paletteFade.dialogY, &paletteFade.dialogWidth, &paletteFade.dialogHeight, (u16)index, &titleDialogData);
    QueueDma(0x6014800, titleDialogBuffer, 0x1780);
    CockpitRequestRedraw();
}

// Removes the title dialog: clears its rectangle of the tile map and its characters.
void knife_title_dialogDelete(void) {
    u8 *tileMap = hudTileMap[cockpitState.bufferIndex];
    s32 height = paletteFade.dialogHeight;
    u32 row;
    u32 col;
    for (row = 0; row < height; row++) {
        for (col = 0; col < paletteFade.dialogWidth; col++) {
            *(u16 *)(tileMap + ((paletteFade.dialogX + col) + ((paletteFade.dialogY + row) << 5)) * 2) = 0;
        }
    }
    if (height != 0 || paletteFade.dialogWidth != 0) {
        MIi_CpuClear32(0, titleDialogBuffer, 0x1780);
        QueueDma(0x6014800, titleDialogBuffer, 0x1780);
        CockpitRequestRedraw();
    }
    paletteFade.dialogHeight = 0;
    paletteFade.dialogWidth = 0;
    displayState.bg[0].scrollY = 0;
}
