#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "engine/disp_reset.h"
#include "engine/obj_move_func.h"
#include "engine/misc.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager.h"
#include "engine/task_state.h"
#include "engine/effect_state.h"
#include "engine/display_state.h"
#include "engine/player.h"
#include "knife/app/knife_hud.h"
#include "game/comerror.h"

// Functions in this file (original names from the debug build):
//   comerror_init (0x02028c44), comerror_move (0x02028e70)

// comerror_init() (0x02028c44): sets up the communication error screen. Shuts the wireless manager down, clears the
// object tables, loads the graphics, builds the message screen and the two BG registers, and creates the player sprite
void comerror_init(void) {
    u8 *app;
    void *manager;
    int i;
    u16 dataId;
    Entity *obj;

    manager = Knife_Comm_WirelessManager_getInstance();
    app = (u8 *)KnifeApp_getInstance();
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
    app[0x18] = 1;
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
    *(u8 **)(infoTaskTable + 0x40) = (u8 *)KnifeApp_getInstance() + 0x1bc;
    knife_MakeMsgScreen(0x7f0 - dataId, comErrorMsgScreen);
    displayState.bg[0].cnt = bgCntTable[0x12];
    displayState.bg[0].scrollX = displayState.bg[0].scrollY = 0;
    displayState.displayFlags = 0x1340;
    displayState.bg[1].cnt = bgCntTable[0x15];
    displayState.bg[1].scrollX = displayState.bg[1].scrollY = 0;
    obj = Set55_Create(savedLocalPlayerIndex);
    obj->spriteSettings.draw = 2;
    obj->spriteSettings.oamPriority = 0;
    obj->x.HALF.HI = 0x80;
    obj->y.HALF.HI = 0xa0;
    playerWork[savedLocalPlayerIndex].state = 7;
    FadeSet(0, 8);
    ((Knife::Hud::HudManager *)((u8 *)KnifeApp_getInstance() + 0x1f8))->setStateOne();
    effectState.timer = 0xb4;
    taskStep++;
}

// comerror_move() (0x02028e70): per-frame update of the communication error screen. State 0 runs the countdown and
// starts the fade-out when the countdown has ended; state 1 resets the display and the object tables and returns to
// the task chain. Every other path (and state 0) ends by calling the function in objMoveFunc and DrawEntities.
void comerror_move(void) {
    u8 *app;

    app = (u8 *)KnifeApp_getInstance();
    CgLoad(2);
    CgLoad(0x15);
    switch (taskSubStep) {
    case 0:
        ((Knife::Hud::HudManager *)(app + 0x1f8))->update(drawBufferIndex);
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        displayState.displayFlags = displayState.displayFlags & 0xfeff;
        if (effectState.timer != 0) {
            effectState.timer = effectState.timer - 1;
            if (effectState.timer == 0) {
                ((Knife::Hud::HudManager *)(app + 0x1f8))->setStateThree();
            }
        }
        if (effectState.timer == 0 && (keysPressed & 1)) {
            SoundReq(0x3e);
            FadeSet(3, 8);
            taskSubStep = taskSubStep + 1;
        }
        break;
    case 1:
        ((Knife::Hud::HudManager *)(app + 0x1f8))->update(drawBufferIndex);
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
