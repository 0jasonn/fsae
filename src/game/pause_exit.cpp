#include "engine/functions.h"
#include "game/scene.h"
#include "engine/misc.h"  // frameCounter.pauseRequest holds the request of the running pause
#include "global.h"
#include "engine/disp_reset.h"
#include "engine/misc.h"
#include "engine/palette_buff.h"
#include "game/keyread.h"
#include "engine/blend_request.h"
#include "engine/player.h"
#include "game/pause_req.h"
#include "knife/comm/comerror_work.h"
#include "knife/comm/wireless_manager.h"
#include "engine/task_state.h"

// The ways out of the pause (back to stage select, to the title, retry) and a few entity helpers.

// pause_exit (0x0205420c): waits for the exit choice of the pause dialog. CommJoyCheck of the three keys (0xd0, 0xe0,
// 0x70) selects option 1, 2 or 3 in pauseState.option; when the delay (pauseState.delayTimer) runs out the chosen option
// plays its sound and starts a white-out (1, 2) or fade-out (3) and advances the pause phase by the option number. Without a
// choice the pause request is cleared.
void pause_exit(void) {
    u8 fadeSpeed;
    if (CommJoyCheck(0xd0)) {
        pauseState.option = 1;
    }
    if (CommJoyCheck(0xe0)) {
        pauseState.option = 2;
    }
    if (CommJoyCheck(0x70)) {
        pauseState.option = 3;
    }
    keyDisable();
    if (--pauseState.delayTimer != 0) {
        return;
    }
    if (pauseState.option != 0) {
        SoundReq(0x80040000);
        if (pauseState.option == 1) {
            fadeSpeed = 8;
            FadeSet(3, fadeSpeed);
            eff_white_out_init(fadeSpeed + 0x880);
            pauseState.phase += 1;
        } else if (pauseState.option == 2) {
            fadeSpeed = 8;
            FadeSet(3, fadeSpeed);
            eff_white_out_init(fadeSpeed + 0x880);
            pauseState.phase += 2;
        } else if (pauseState.option == 3) {
            fadeSpeed = 8;
            FadeSet(1, fadeSpeed);
            eff_fade_out_init(fadeSpeed + 0x880);
            pauseState.phase += 3;
        }
    } else {
        frameCounter.pauseRequest = 0;
        pauseState.phase = 0;
        pauseState.confirmLevel = 0;
    }
}

extern u16 data_0212c520;

extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u8 plScratchBuffer[];
extern const EntityFunc entityDispatchTable[];

extern const s8 *const liftOffsetTables[];

extern const VoidFunc rankingStepTable[];

// Once the fade is over, clears the screen and objects and goes back to the stage select.
void pause_return(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    if (gameState.stageNo == 5) {
        UnlockTokiWave();
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    Task_Chain(5);
}

// pause_return_to_title() (0x020543ac): runs once the fade is over. In wireless play it first closes the session
// (turnOff, or waits while the manager is busy or in states 3, 0xd and 0xf) and marks the pause as closing the link;
// otherwise, or when the manager is idle (state 0), it clears the objects, messages and communication state and chains
// to the title (task 0xc) or, when the link was not being closed, reloads the game start (task 7).
void pause_return_to_title(void) {
    void *manager;
    s32 state;
    u8 one;

    if (blendRequest.blendEnabled != 0) {
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        manager = Knife_Comm_WirelessManager_getInstance();
        state = ((Knife::Comm::WirelessManager *)(manager))->getState();
        if (Knife_Comm_WirelessManager_isCallPending(manager)) {
            return;
        }
        one = 1;
        pauseState.closingLink = one;
        switch (state) {
        case 0:
            break;
        case 3:
        case 0xd:
        case 0xf:
            return;
        case 8:
            Knife_Comm_WirelessManager_turnOff(manager);
            commClosing = one;
            return;
        case 0xb:
            commClosing = one;
            return;
        default:
            Knife_Comm_WirelessManager_turnOff(manager);
            commClosing = 1;
            return;
        }
    }
    if (gameState.stageNo == 5) {
        UnlockTokiWave();
    }
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    ComInitState();
    commClosing = 0;
    if (pauseState.closingLink == 0) {
        Task_Chain(7);
        subTask_game_start_reload();
        ChangeSubTask(3);
        taskSubStep = 1;
    } else {
        Task_Chain(0xc);
    }
}

extern u16 data_0212c520;

extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u8 plScratchBuffer[];
extern const EntityFunc entityDispatchTable[];

extern const s8 *const liftOffsetTables[];

extern const VoidFunc rankingStepTable[];

// Once the fade is over, clears the screen and objects and restarts the stage with continueFlag set, so the saved
// record is restored.
void pause_retry(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    MemClearFast(&pauseState, sizeof(pauseState));
    gameState.continueFlag = 1;
    objActionsFrozen = 1;
    data_0212c520 = 1;
    taskStep = 1;
    taskSubStep = 0;
}

// In wireless play clears the keys of every player except the one who paused.
void keyDisable(void) {
    u8 i;
    u8 playerCount;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        return;
    }
    playerCount = frameCounter.pauseRequest & 3;
    for (i = 0; i < 4; i++) {
        if (i != playerCount) {
            playerKeys[i] = 0;
        }
    }
}

// Runs the entry of entityDispatchTable for e->objId (the handler of objKind 1).
void Entity_DispatchByUnk09(Entity *e) {
    entityDispatchTable[e->objId](e);
}

// Runs the control of player e->type (func_02086740) with keysHeld and keysPressed set to that player's keys.
void LinkControl(Entity *e) {
    u16 savedA;
    u16 savedB;
    u8 mode;

    savedA = keysHeld;
    savedB = keysPressed;
    mode = taskId;
    data_0212c534 = e;
    if (mode == 2 || mode == 10) {
        keysHeld = playerKeysPrev[e->type];
        keysPressed = playerKeys[e->type];
    }
    func_02086740(e);
    keysHeld = savedA;
    keysPressed = savedB;
}

// Turns on double size affine drawing for e: allocates an affine slot and writes unscaled parameters to it.
void Entity_InitAffineDouble(Entity *e) {
    u32 settings;

    settings = *(u32 *)&e->spriteSettings;
    *(u32 *)&e->spriteSettings = (settings & ~0x300) | 0x200;
    AllocAffineSlot(e);
    scrollArgs[0] = 0x100;
    scrollArgs[1] = 0x100;
    scrollArgs[2] = 0;
    ObjAffineSet(scrollArgs, objAffineSet + (((*(u32 *)&e->spriteSettings) << 2) >> 27) * 0x20);
    ObjAffineSet(scrollArgs, objAffineSetAlt + (((*(u32 *)&e->spriteSettings) << 2) >> 27) * 0x20);
}

// Writes the affine parameters of e: the two scale words at unk_6c + 0xc and 0x10, no rotation.
void KobitoDemo(Entity *e) {
    scrollArgs[0] = *(u32 *)&e->unk_6c[0xc];
    scrollArgs[1] = *(u32 *)&e->unk_6c[0x10];
    scrollArgs[2] = 0;
    ObjAffineSet(scrollArgs, objAffineSet + e->spriteSettings.affineSlot * 0x20);
    ObjAffineSet(scrollArgs, objAffineSetAlt + e->spriteSettings.affineSlot * 0x20);
}
