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

// Opening task: the steps of the opening demo and title screen, their VRAM and palette callback and the mist and colour
// effects.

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
// that title_init saved at the start of titleDialogBlock, then releases the opening's VRAM and virtual screen.
// The ROM loads the saved word's address before materialising the register address: that only comes out with copy
// propagation off for the local (mwcc otherwise folds `mode` into the expression and schedules the register first).
#pragma push
#pragma opt_propagation off
void OpeningTaskFinalzie(void) {
    u32 mode = titleDialogBlock.savedDispMode;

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
