#include "engine/functions.h"
#include "engine/obj_move_func.h"
#include "global.h"
#include "ui/doorsel.h"
#include "engine/task_state.h"
#include "engine/disp_reset.h"
#include "engine/player.h"
#include "engine/misc.h"
#include "engine/com_work.h"
#include "engine/display_state.h"
#include "engine/map_state.h"
#include "engine/effect_state.h"
#include "actor/object/crystal.h"
#include "actor/object/zeldafade.h"
#include "ui/doorsel_init.h"
#include "game/keyclear_api.h"
#include "ui/doorsel_appear.h"
#include "types.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "game/ending.h"
#include "engine/local_player_index.h"
#include "ui/doorsel_4.h"
#include "ui/doorsel_exit.h"

// Door select screen: DoorSelTask and the steps it runs (init, appear, shutter, selection, door opening, exit).

// Steps of the door select (taskStep).
static VoidFunc doorSelSteps[] = {
    doorsel_init, doorsel_sync, doorsel_appear, doorsel_shutter, doorsel_select, doorsel_dooropen, doorsel_exit,
};

// Set works of the screen, 5 bytes each (kind, two parameters, x, y), ended by kind 0.
static const u8 doorSelSetWorkTable[] = {
    0x31, 0,  0, 0,   0,
    0x31, 1,  2, 0,   0,
    0x31, 2,  1, 0,   0,
    0x31, 8,  0, 0,   0,
    0x31, 9,  0, 32,  32,
    0x31, 9,  0, 120, 80,
    0x31, 9,  0, 200, 140,
    0x31, 10, 0, 48,  48,
    0x31, 10, 0, 120, 158,
    0,
};

// Difficulty of each door.
static u8 doorsel_difficultyBySelection[] = {0, 2, 1};

// Start positions of the players, (x, y) pairs for 2, then 3, then 4 players.
static s16 doorSelPlayerPos[] = {
    96, 200, 144, 200,
    88, 192, 120, 208, 152, 192,
    80, 192, 104, 208, 136, 208, 160, 192,
};

// DoorSelTask (0x0202a968): runs the current door select step, then the frame's shared update.
void DoorSelTask(void) {
    doorSelSteps[taskStep]();
    objMoveFunc();
    DrawEntities();
}

// First step of the door select: resets display and object work, loads the graphics of the stage, sets up the
// backgrounds, finds the number of doors open (entryCount) from the keys or the stage progress and starts the Zelda
// fade.
void doorsel_init(void) {
    int i;
    DispReset();
    ObjWorkPoolClear();
    ObjMoveInit();
    DemoBgBuffClear();
    MIi_CpuClear16(0, &effectState, 0x28);
    gameState.themeNo = 0;
    for (i = 0; i < 4; i++) {
        playerWork[i].paletteBits.color = comWork.recv[i].bits.playerColor;
    }
    CgLoad(2);
    switch (gameState.stageNo) {
    case 2:
        CgLoad(0x23);
        DataLoad(0xc);
        break;
    case 6:
        CgLoad(0x34);
        DataLoad(0x28);
        break;
    case 5:
        CgLoad(0x35);
        DataLoad(0x29);
        break;
    }
    displayState.bg[0].cnt = 0x1e40;
    displayState.bg[1].cnt = 0x1d41;
    displayState.bg[2].cnt = 0x1c42;
    displayState.bg[2].scrollY = 0;
    displayState.bg[2].scrollX = 0;
    displayState.bg[1].scrollY = 0;
    displayState.bg[1].scrollX = 0;
    displayState.bg[0].scrollY = 0;
    displayState.bg[0].scrollX = 0;
    mapState.scrollY = 0;
    mapState.scrollX = 0;
    SetTblSetWorks(doorSelSetWorkTable);
    effectState.selection = 0;
    switch (gameState.stageNo) {
    case 2:
        effectState.entryCount = ClearKeyCheck();
        break;
    case 5: {
        int level = gameState.slotWords[0].stageProgress & 3;
        effectState.entryCount = level == 3 ? 3 : level + 1;
        break;
    }
    case 6: {
        int level = (gameState.slotWords[0].stageProgress >> 2) & 3;
        effectState.entryCount = level == 0 ? 1 : level;
        break;
    }
    }
    effectState.progress = 0;
    effectState.stepIndex = 2;
    displayState.displayFlags |= 0x1700;
    ZeldaFadeSet(NULL, 1);
    taskStep++;
    taskSubStep = 0;
}

// Step that only goes on to the next step.
void doorsel_sync(void) {
    taskStep = taskStep + 1;
    taskSubStep = 0;
}

// Position table lookup by player count: tables hold one (x, y) pair per player, with the entries for 2, 3 and 4 players
// stored one after another (2 pairs, then 3 pairs at +4 shorts, then 4 pairs at +10 shorts).
s16 *GetTablePlNum(s16 *table, u8 index) {
    switch (gameState.playerCount) {
    case 2:
    default:
        return table + index * 2;
    case 3:
        return table + 4 + index * 2;
    case 4:
        return table + 10 + index * 2;
    }
}

// doorsel_appear (0x0202abfc): steps 0, 1 and 2 of the door select appear sequence. Step 0 sets up the sprite of
// every player (position from doorSelPlayerPos), then sets the timer in effectState and advances the step; step 1 walks
// each link to its door; step 2 counts the timer down and then picks the next door select step from the number of
// entries.
void doorsel_appear(void) {
    u8 i;

    switch (taskSubStep) {
    case 0:
        for (i = 0; i < gameState.playerCount; i++) {
            s16 *pos = GetTablePlNum(doorSelPlayerPos, i);
            Entity *sprite = Set56_Create(i);
            sprite->spriteSettings.draw = 2;
            sprite->x.HALF.HI = pos[0] + 8;
            sprite->y.HALF.HI = pos[1] + 0x10;
            sprite->animationState = 0;
            sprite->groundFxOffsetY = 3;
            sprite->drawFlags.shadowMode = 1;
            sprite->tileLo = (i << 5) + 0x80;
            sprite->spriteSettings.drawList = 0;
            sprite->spriteSettings.oamPriority = 0;
            sprite->spriteSettings.tileHi = 2;
        }
        taskSubStep++;
        effectState.timer = 0x40;
        break;
    case 1:
        for (i = 0; i < gameState.playerCount; i++) {
            DemoLinkWalkSet(i, 0x40, 0);
        }
        taskSubStep++;
        break;
    case 2:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        taskSubStep = 0;
        switch (effectState.entryCount) {
        default:
        case 1:
            keyClear();
            taskStep = 5;
            break;
        case 2:
            keyClear();
            taskStep = 4;
            break;
        case 3:
            taskStep = 3;
            break;
        }
        break;
    }
}

// The shutter steps are kept in taskSubStep: 0 starts the shutter with a 30 frame timer, 1 counts it down and
// closes, 2 runs the shutter frames until the display shadow reaches 0x60, then advances taskStep.
// Timer: effectState.timer. Shadow: displayState.bg[1].scrollY.

// Door selection step that closes the shutter: waits 30 frames, then scrolls BG 1 down to 0x60 (A skips) and goes to
// the next task step.
void doorsel_shutter(void) {
    u8 step = taskSubStep;

    switch (step) {
    case 0:
        effectState.timer = 0x1e;
        taskSubStep = step + 1;
        break;
    case 1:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer != 0) {
            return;
        }
        taskSubStep = step + 1;
        keyClear();
        effectState.timer = 0;
        SoundReq(0x7c);
        break;
    case 2:
        if (CommFrameSync() == 0) {
            return;
        }
        CommUpdateJoy();
        effectState.timer = effectState.timer + 1;
        if (effectState.timer & 1) {
            displayState.bg[1].scrollY = displayState.bg[1].scrollY + 1;
        }
        if (playerKeys[0] & 1) {
            displayState.bg[1].scrollY = 0x60;
        }
        if (displayState.bg[1].scrollY > 0x60) {
            taskStep = taskStep + 1;
            taskSubStep = 0;
            SoundReq(0x7d);
        }
        CommFrameUpdate();
        break;
    }
}

// Button check of the door selection screen: A restarts the selection (state 5 for taskStep, effectState.progress set),
// B counts the cancel, finishes the Zelda fade, plays 0x3f, starts a fade and sets the telop timer to 60 frames.
void ab_check(void) {
    if (playerKeys[0] & 1) {
        taskStep = 5;
        taskSubStep = 0;
        effectState.progress = 1;
        return;
    }
    if (playerKeys[0] & 2) {
        taskSubStep++;
        ZeldaFadeFinish();
        SoundReq(0x3f);
        FadeSet(3, 8);
        effectState.timer = 0x3c;
    }
}

// Door select screen, selection step (0x0202af70). taskSubStep selects the action. effectState holds
// the selected entry (selection), the number of entries (entryCount) and the timer.

// doorsel_select (0x0202af70): step 0 sets up the sprite work of the screen, step 1 moves the cursor with left and right
// (wrapping, 3 entries; with 2 entries it toggles) or calls ab_check, step 2 counts the timer down and then returns
// to the task chain.
void doorsel_select(void) {
    EffectState *state = &effectState;
    s32 selection;

    switch (taskSubStep) {
    case 0:
        taskSubStep = taskSubStep + 1;
        if (state->entryCount == 3) {
            displayState.displayFlags = displayState.displayFlags & 0xfdff;
        }
        GetSetWork(0x31, 3, 0);
        GetSetWork(0x31, 3, 2);
        GetSetWork(0x31, 3, 1);
        if (localPlayerIndex != 0) {
            GetSetWork(0x31, 0xe, 0);
        } else {
            GetSetWork(0x31, 0xc, 0);
            GetSetWork(0x31, 0xd, 0);
            GetSetWork(0x31, 0xf, 0);
            GetSetWork(0x31, 0x10, 0);
            GetSetWork(0x31, 0x10, 1);
            GetSetWork(0x31, 0x10, 2);
        }
        keyClear();
        break;
    case 1:
        if (CommFrameSync() == 0) {
            return;
        }
        CommUpdateJoy();
        if (state->entryCount >= 2) {
            if (playerKeys[0] & 0x20) {
                if (state->entryCount == 2) {
                    selection = 2;
                    if (state->selection != 0) {
                        selection = 0;
                    }
                } else {
                    selection = state->selection + 1;
                    if (state->selection >= 2) {
                        selection = 0;
                    }
                }
                state->selection = selection;
                SoundReq(0x3d);
            } else if (playerKeys[0] & 0x10) {
                if (state->entryCount == 2) {
                    selection = 2;
                    if (state->selection != 0) {
                        selection = 0;
                    }
                } else {
                    selection = state->selection - 1;
                    if (state->selection == 0) {
                        selection = 2;
                    }
                }
                state->selection = selection;
                SoundReq(0x3d);
            } else {
                ab_check();
            }
        } else {
            ab_check();
        }
        CommFrameUpdate();
        break;
    case 2:
        if (CommFrameSync() == 0) {
            return;
        }
        CommUpdateJoy();
        state->timer = state->timer - 1;
        if (state->timer == 0) {
            DispReset();
            ComFinishNoResult();
            Task_Chain(5);
            return;
        }
        CommFrameUpdate();
        break;
    }
}

// doorsel_dooropen(), 0x0202b18c: the door opening sequence after the selection. taskSubStep is the step (0..7),
// effectState holds the timer and the animation bytes (progress, stepTimer, stepIndex). The A button skips the
// waiting steps 2..4. Step 3 goes through the state pointer: its byte stores make mwcc reload taskSubStep there,
// as in the ROM, while the other steps use effectState directly (their constants are stored one at a time).
void doorsel_dooropen(void) {
    EffectState *state = &effectState;
    u8 i;

    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    if ((playerKeys[0] & 1) && taskSubStep >= 2 && taskSubStep <= 4) {
        taskSubStep = 4;
        effectState.timer = 1;
    }
    switch (taskSubStep) {
    case 0:
        SoundReq(0x3e);
        effectState.timer = 0x1e;
        if (gameState.stageNo != 5 && gameState.stageNo != 6) {
            taskSubStep = taskSubStep + 1;
        } else {
            effectState.progress = 2;
            effectState.timer = 0x28;
            taskSubStep = 5;
        }
        break;
    case 1:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            taskSubStep = taskSubStep + 1;
            SoundReq(0xf);
            for (i = 0; i < gameState.playerCount; i++) {
                playerWork[i].state = 4;
                playerWork[i].stateTimer = 0xff;
            }
            effectState.stepTimer = 0x20;
            GetSetWork(0x31, 0xb, 0);
            GetSetWork(0x31, 0xb, 1);
            GetSetWork(0x31, 0xb, 2);
            effectState.timer = 0xb4;
        }
        break;
    case 2:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            taskSubStep = taskSubStep + 1;
            effectState.stepIndex = 4;
        }
        break;
    case 3:
        state->stepTimer -= 1;
        if (state->stepTimer < 0x18) {
            effectState.stepIndex = 8;
        }
        if (state->stepTimer < 8) {
            effectState.stepIndex = 0xc;
            state->timer = 0x78;
            taskSubStep = taskSubStep + 1;
        }
        break;
    case 4:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            taskSubStep = taskSubStep + 1;
            CgLoad(0x23);
            GetSetWork(0x31, (u8)(effectState.selection + 5), 0);
            effectState.progress = 2;
            effectState.timer = 0x28;
        }
        break;
    case 5:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            taskSubStep = taskSubStep + 1;
            effectState.progress = 3;
        }
        break;
    case 6:
        if (effectState.progress == 4) {
            taskSubStep = taskSubStep + 1;
            effectState.timer = 0x3c;
        }
        break;
    case 7:
        effectState.timer = effectState.timer - 1;
        if (effectState.timer == 0) {
            taskStep = taskStep + 1;
            taskSubStep = 0;
            effectState.progress = 5;
            keyClear();
            return;
        }
        break;
    }
    CommFrameUpdate();
}

// doorsel_exit (0x0202b470): leaves the door select screen once the fade has finished. In the two story modes
// (gameState.stageNo 5 and 6) the selection decides the next step (gameState.floorNo), otherwise it sets gameState byte 3
// from doorsel_difficultyBySelection. effectState.selection is the selection.
void doorsel_exit(void) {
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    if (ZeldaFadeFlagGet() != 0) {
        ZeldaFadeFinish();
        DispReset();
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        ObjMoveInit();
        ObjWorkPoolClear();
        ComFinishNoResult();
        if (gameState.stageNo != 5 && gameState.stageNo != 6) {
            gameState.difficulty = doorsel_difficultyBySelection[effectState.selection];
        } else {
            switch (effectState.selection) {
            case 0:
                gameState.floorNo = 0;
                break;
            case 1:
                gameState.floorNo = 2;
                break;
            case 2:
                gameState.floorNo = 1;
                break;
            }
        }
        Task_Chain(2);
    } else {
        CommFrameUpdate();
    }
}
