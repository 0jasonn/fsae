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
#include "engine/data_0212c500.h"

// Pause exit and return: pause_exit, pause_return, pause_return_to_title, pause_retry, keyDisable,
// Entity_DispatchByUnk09, LinkControl, Entity_InitSpriteColor, KobitoDemo.

// pause_exit (0x0205420c): waits for the exit choice of the pause dialog. CommJoyCheck of the three keys (0xd0, 0xe0,
// 0x70) selects option 1, 2 or 3 in pauseState.option; when the delay (pauseState.mode) runs out the chosen option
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
    if (--pauseState.mode != 0) {
        return;
    }
    if (pauseState.option != 0) {
        SoundReq(0x80040000);
        if (pauseState.option == 1) {
            fadeSpeed = 8;
            FadeSet(3, fadeSpeed);
            eff_white_out_init(fadeSpeed + 0x880);
            pauseState.count += 1;
        } else if (pauseState.option == 2) {
            fadeSpeed = 8;
            FadeSet(3, fadeSpeed);
            eff_white_out_init(fadeSpeed + 0x880);
            pauseState.count += 2;
        } else if (pauseState.option == 3) {
            fadeSpeed = 8;
            FadeSet(1, fadeSpeed);
            eff_fade_out_init(fadeSpeed + 0x880);
            pauseState.count += 3;
        }
    } else {
        frameCounter.pauseRequest = 0;
        pauseState.count = 0;
        pauseState.resetFlag = 0;
    }
}

extern u8 data_0212c4b8;
extern u8 data_0212c4d4;
extern u16 data_0212c520;

extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern u8 data_0212c4e4;
extern u16 data_0212c510;
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u8 plScratchBuffer[];
extern const EntityFunc entityDispatchTable[];

extern const u32 data_021186e4[];

extern const s8 *const data_0211525c[];

extern const VoidFunc rankingStepTable[];

void pause_return(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    if (gameState.unk_01 == 5) {
        UnlockTokiWave();
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    data_021355a0[0] = 0x6739;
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
        manager = func_020909c8();
        state = ((Knife::Comm::WirelessManager *)(manager))->getState();
        if (func_02090ecc(manager)) {
            return;
        }
        one = 1;
        pauseState.unk_0f = one;
        switch (state) {
        case 0:
            break;
        case 3:
        case 0xd:
        case 0xf:
            return;
        case 8:
            Knife_Comm_WirelessManager_turnOff(manager);
            data_0212c4d4 = one;
            return;
        case 0xb:
            data_0212c4d4 = one;
            return;
        default:
            Knife_Comm_WirelessManager_turnOff(manager);
            data_0212c4d4 = 1;
            return;
        }
    }
    if (gameState.unk_01 == 5) {
        UnlockTokiWave();
    }
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    ComInitState();
    data_0212c4d4 = 0;
    if (pauseState.unk_0f == 0) {
        Task_Chain(7);
        subTask_game_start_reload();
        func_020827a8(3);
        data_0212c4dc = 1;
    } else {
        Task_Chain(0xc);
    }
}

extern u8 data_0212c4b8;
extern u8 data_0212c4d4;
extern u16 data_0212c520;

extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern u8 data_0212c4e4;
extern u16 data_0212c510;
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u8 plScratchBuffer[];
extern const EntityFunc entityDispatchTable[];

extern const u32 data_021186e4[];

extern const s8 *const data_0211525c[];

extern const VoidFunc rankingStepTable[];

void pause_retry(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    data_021355a0[0] = 0;
    ObjWorkPoolClear();
    ObjMoveInit();
    MessageInitialize();
    TelopInitialize();
    MemClearFast(&pauseState, sizeof(pauseState));
    gameState.unk_8c = 1;
    data_0212c4b8 = 1;
    data_0212c520 = 1;
    data_0212c500 = 1;
    data_0212c4dc = 0;
}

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

void Entity_DispatchByUnk09(Entity *e) {
    entityDispatchTable[e->objId](e);
}

void LinkControl(Entity *e) {
    u16 savedA;
    u16 savedB;
    u8 mode;

    savedA = data_0212c514;
    savedB = data_0212c510;
    mode = data_0212c4e4;
    data_0212c534 = e;
    if (mode == 2 || mode == 10) {
        data_0212c514 = playerKeysPrev[e->type];
        data_0212c510 = playerKeys[e->type];
    }
    func_02086740(e);
    data_0212c514 = savedA;
    data_0212c510 = savedB;
}

void Entity_InitSpriteColor(Entity *e) {
    u32 settings;

    settings = *(u32 *)&e->spriteSettings;
    *(u32 *)&e->spriteSettings = (settings & ~0x300) | 0x200;
    func_02085cf8(e);
    scrollArgs[0] = 0x100;
    scrollArgs[1] = 0x100;
    scrollArgs[2] = 0;
    func_02083000(scrollArgs, objAffineSet + (((*(u32 *)&e->spriteSettings) << 2) >> 27) * 0x20);
    func_02083000(scrollArgs, objAffineSetAlt + (((*(u32 *)&e->spriteSettings) << 2) >> 27) * 0x20);
}

void KobitoDemo(Entity *e) {
    scrollArgs[0] = *(u32 *)&e->unk_6c[0xc];
    scrollArgs[1] = *(u32 *)&e->unk_6c[0x10];
    scrollArgs[2] = 0;
    func_02083000(scrollArgs, objAffineSet + (e->spriteSettings.b24 >> 1) * 0x20);
    func_02083000(scrollArgs, objAffineSetAlt + (e->spriteSettings.b24 >> 1) * 0x20);
}
