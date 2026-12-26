#include "engine/functions.h"
#include "game/bginit.h"
#include "game/check.h"
#include "knife/comm/singleplay_init.h"
#include "game/player.h"
#include "game/shikake.h"
#include "engine/player.h"
#include "game/multiplay.h"
#include "global.h"
#include "engine/display_state.h"
#include "engine/frame_counter.h"
#include "engine/task_state.h"
#include "game/cockpit.h"
#include "game/jyouchuu.h"
#include "game/encnt.h"
#include "game/makemap.h"

// Stage build steps (0x02047838 to 0x02047b14). makemap_sync_0204794c is a three-phase sync helper, makemap_nop_020479d4 is
// a bare return, makemap_30 is the last step.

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
    data_0216efa8 = 0;
    frameCounter.timer = 0xa;
    SetCgColor(0, 0);
    SetCgColor(0xe, 0xffff);
    displayState.displayFlags = 0;
    *(u32 *)0x04000000 = ConvertDispCntToTWL(0, *(u32 *)0x04000000);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
}

void makemap_sync_0204794c(void) {
    switch (data_0216efa8) {
    case 0:
        ComRequest(4);
        data_0216efa8++;
        break;
    case 1:
        if (WXC_GetStateCode() == 1) {
            data_0216efa8++;
        }
        break;
    case 2: {
        u8 zero = 0;
        taskSubStep += 2;
        data_0216efa8 = zero;
        effectState.entryCount = zero;
        break;
    }
    }
}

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
