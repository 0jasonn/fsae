#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm.h"
#include "engine/task_state.h"
#include "engine/disp_reset.h"
#include "game/comerror_wait.h"
#include "knife/app/knife_app.h"
#include "engine/bg_cnt_table.h"
#include "engine/obj_move_func.h"
#include "engine/misc.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager.h"
#include "engine/effect_state.h"
#include "engine/display_state.h"
#include "engine/player.h"
#include "knife/app/knife_hud.h"
#include "game/comerror.h"
#include "knife/comm/msgscrn.h"

// The communication error screen: the info task that runs it (wait, set up, per frame). Original names from the debug
// build: comerror_wait, comerror_init, comerror_move.

// Steps of the info task, indexed by taskStep
static void (*infoTaskTable[])(void) = {comerror_wait, comerror_init, comerror_move};

// Message window of the error text (framed, centered text), drawn to the screen map and character base in VRAM
static KnifeMsgScrn comErrorMsgScreen = {
    (u16 *)0x06001080, (u8 *)0x06008000, {0}, 0, 0x3000, 7, 1, 0, 1, 1, 15, {1}, 240,
};

// CommInfoTask (0x02028b34): calls the info task for taskStep.
void CommInfoTask(void) {
    infoTaskTable[taskStep]();
}

// comerror_wait (0x02028b58): phase 0 resets the screen and the object work and starts a 0x3c frame wait
// (effectState.timer); phase 1 counts the wait down and when it runs out starts over and advances taskStep.
void comerror_wait(void) {
    KnifeApp *knife;
    u8 state;
    u8 next;

    knife = KnifeApp_getInstance();
    CgLoad(2);
    CgLoad(0x15);
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    state = taskSubStep;
    switch (state) {
    case 0:
        DispReset();
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        ZeldaFadeFinish();
        subtask_dispReset(1);
        knife->wirelessIcon.visible = 0;
        ObjWorkPoolClear();
        ObjMoveInit();
        ComInitState();
        soundReqBlocked = 0;
        SoundInit();
        SoundReq(0x80010000);
        next = taskSubStep + 1;
        effectState.timer = 0x3c;
        taskSubStep = next;
        break;
    case 1:
        effectState.timer -= 1;
        if (effectState.timer == 0) {
            taskSubStep = 0;
            taskStep += 1;
        }
        break;
    default:
        break;
    }
}

// comerror_init() (0x02028c44): sets up the communication error screen. Shuts the wireless manager down, clears the
// object tables, loads the graphics, builds the message screen and the two BG registers, and creates the player sprite
void comerror_init(void) {
    KnifeApp *app;
    void *manager;
    int i;
    u16 dataId;
    Entity *obj;

    manager = Knife_Comm_WirelessManager_getInstance();
    app = KnifeApp_getInstance();
    ObjWorkPoolClear();
    ObjMoveInit();
    VGroupInit();
    InitObjColor();
    MessageInitialize();
    TelopInitialize();
    MIi_CpuClearFast(0, (void *)0x06014000, 0x4000);
    MIi_CpuClearFast(0, (void *)0x06001000, 0x800);
    while (Knife_Comm_WirelessManager_turnOff(manager) == 0) {
        OS_WaitVBlankIntr();
        Knife_Comm_WirelessManager_update(manager);
    }
    while (((Knife::Comm::WirelessManager *)manager)->getState() != 0) {
        OS_WaitVBlankIntr();
        Knife_Comm_WirelessManager_update(manager);
    }
    app->wirelessIcon.visible = 1;
    for (i = 0; i < 4; i++) {
        playerWork[i].paletteBits.color = savedLocalPlayerColor;
    }
    CgLoad(2);
    CgLoad(0x15);
    dataId = 0x1b;
    DataLoad(dataId);
    DataLoad(1);
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ChangeSubTask(8);
    comErrorMsgScreen.appWork = &KnifeApp_getInstance()->screenTokenizer;
    knife_MakeMsgScreen(0x7f0 - dataId, &comErrorMsgScreen);
    displayState.bg[0].cnt = bgCntTable[0x12];
    displayState.bg[0].scrollX = displayState.bg[0].scrollY = 0;
    displayState.displayFlags = 0x1340;
    displayState.bg[1].cnt = bgCntTable[0x15];
    displayState.bg[1].scrollX = displayState.bg[1].scrollY = 0;
    obj = Set56_Create(savedLocalPlayerIndex);
    obj->spriteSettings.draw = 2;
    obj->spriteSettings.oamPriority = 0;
    obj->x.HALF.HI = 0x80;
    obj->y.HALF.HI = 0xa0;
    playerWork[savedLocalPlayerIndex].state = 7;
    FadeSet(0, 8);
    (&KnifeApp_getInstance()->hud)->setStateOne();
    effectState.timer = 0xb4;
    taskStep++;
}

// comerror_move() (0x02028e70): per-frame update of the communication error screen. State 0 runs the countdown and
// starts the fade-out when the countdown has ended; state 1 resets the display and the object tables and returns to
// the task chain. Every other path (and state 0) ends by calling the function in objMoveFunc and DrawEntities.
void comerror_move(void) {
    KnifeApp *app;

    app = KnifeApp_getInstance();
    CgLoad(2);
    CgLoad(0x15);
    switch (taskSubStep) {
    case 0:
        app->hud.update(drawBufferIndex);
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        displayState.displayFlags = displayState.displayFlags & 0xfeff;
        if (effectState.timer != 0) {
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                app->hud.setStateThree();
            }
        }
        if (effectState.timer == 0 && (keysPressed & 1)) {
            SoundReq(0x3e);
            FadeSet(3, 8);
            taskSubStep = taskSubStep + 1;
        }
        break;
    case 1:
        app->hud.update(drawBufferIndex);
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        DispReset();
        *(u16 *)0x05000000 = 0x6739;
        mainPaletteBuffer[0] = 0x6739;
        ObjMoveInit();
        ObjWorkPoolClear();
        Task_Chain(7);
        ChangeSubTask(2);
        return;
    default:
        break;
    }
    objMoveFunc();
    DrawEntities();
}
