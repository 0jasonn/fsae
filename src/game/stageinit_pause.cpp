#include "engine/functions.h"
#include "game/scene.h"
#include "global.h"

// Random block set-ups of stages (two position lists each) and the pause entry points.

// Places the blocks of one of two position lists, picked at random.
void knife_native_init_0537bc(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_0537bc_set, param);
    } else {
        RandomBlockSet(spawnList_0537bc_clear, param);
    }
}

// Places the blocks of one of two position lists, picked at random.
void knife_native_init_0537f8(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_0537f8_set, param);
    } else {
        RandomBlockSet(spawnList_0537f8_clear, param);
    }
}

// Places the blocks of one of two position lists, picked at random.
void knife_native_init_053834(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_053834_set, param);
    } else {
        RandomBlockSet(spawnList_053834_clear, param);
    }
}

// Places the blocks of one of two position lists, picked at random.
void knife_native_init_053870(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_053870_set, param);
    } else {
        RandomBlockSet(spawnList_053870_clear, param);
    }
}

// Places the blocks of one of two position lists, picked at random.
void knife_native_init_0538ac(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_0538ac_set, param);
    } else {
        RandomBlockSet(spawnList_0538ac_clear, param);
    }
}

// Places the blocks of one of two position lists, picked at random.
void knife_native_init_0538e8(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_0538e8_set, param);
    } else {
        RandomBlockSet(spawnList_0538e8_clear, param);
    }
}

// Clears the pause state and the pause dialog window
void Scene_ResetOverlayState(void) {
    MemClearFast(&pauseState, sizeof(pauseState));
    Knife_Message_selectionDialog_clear(&pauseDialogWindow);
    frameCounter.pauseRequest = 0;
}

// Block and unblock the pause request
void Scene_SetFlag5(void) {
    pauseState.pauseBlocked = 1;
}

// Allows pause requests again.
void Scene_ClearFlag5(void) {
    pauseState.pauseBlocked = 0;
}

// Runs the handler of the current pause step
void Pause(void) {
    pauseHandlerTable[pauseState.phase]();
}

// Checks the START key of every player for a pause request and passes it to pause_req. (Provisional name.)
void pause_init(void) {
    u8 i;
    if (blendRequest.blendEnabled != 0 || pauseState.pauseBlocked != 0) {
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        for (i = 0; i < gameState.playerCount; i++) {
            if ((playerKeys[i] & 0x8) != 0 && (playerKeysPrev[i] & 0x1000) == 0
                && (s8)playerWork[i].entity->iframes >= 0) {
                pause_req(i);
            }
        }
        return;
    }
    if ((playerKeys[0] & 0x8) == 0) {
        return;
    }
    if ((playerKeysPrev[0] & 0x1000) != 0 && (playerKeysPrev[1] & 0x1000) != 0) {
        return;
    }
    if ((s8)playerWork[0].entity->iframes < 0 && (s8)playerWork[1].entity->iframes < 0) {
        return;
    }
    pause_req(0);
}
