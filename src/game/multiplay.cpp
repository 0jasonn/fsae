#include "engine/functions.h"
#include "game/multiplay.h"
#include "engine/task_state.h"
#include "global.h"
#include "engine/disp_reset.h"
#include "engine/local_player_index.h"
#include "game/clearbuf.h"
#include "game/player.h"
#include "game/randomset.h"

// Multiplayer game flow: multiplay_dummy, multiplay_init, multiplay_restart, multiplay_sync, multiplay_makemap.

// multiplay_* and the start of makemap (0x02047478 to 0x02047838).

// Bumps the state byte; the multiplay dummy task only advances the phase counter.
void multiplay_dummy(void) {
    taskStep++;
}

// multiplay_init (0x02047490): resets the display and the multiplay work once the blend request is idle. Copies the
// low two bits of each player's status word (comWork.recv[i].bits) into bits 2-3 of the player flag byte, clears the
// player work, points localPlayerWork at the local player's slot and advances the state byte.
void multiplay_init(void) {
    int i;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    MultiWorkInit();
    for (i = 0; i < 4; i++) {
        playerWork[i].paletteBits.color = comWork.recv[i].bits.playerColor;
    }
    PlWorkClear();
    frameCounter.stopRequest = 0;
    localPlayerWork = &playerWork[localPlayerIndex];
    taskStep++;
}

// multiplay_restart (0x02047564): starts the next floor of a multiplay game. The per-player state (counters, kakera,
// held item, health, hearts and the packed power/defense/speed counters of the nut bits) is restored from the saved
// record multiSaveBlock when a game is being continued (gameState.continueFlag) and saved into it otherwise; then the display,
// work buffers and scene are reset and the multiplay state byte advances.
void multiplay_restart(void) {
    int i;

    gameState.keys[0] = gameState.keys[1] = gameState.keys[2] = gameState.keys[3] = 0;
    gameState.targetX = gameState.targetY = 0;
    gameState.clearState = 1;
    gameState.radarFlags &= 1;
    gameState.frameCount = 0;
    gameState.battleBgmCount = 0;
    gameState.currentBgmId = 0xffff;
    if (gameState.continueFlag != 0) {
        for (i = 0; i < 4; i++) {
            gameState.playerCounters[i] = multiSaveBlock.counters[i];
            gameState.kakeraCount[i] = multiSaveBlock.kakeraCount[i];
            gameState.heldItems[i] = multiSaveBlock.heldItems[i];
            gameState.health[i] = multiSaveBlock.health[i];
            gameState.maxHearts[i] = multiSaveBlock.maxHearts[i];
            playerWork[i].nutBits.power = multiSaveBlock.nutBits[i] & 3;
            playerWork[i].nutBits.defense = (multiSaveBlock.nutBits[i] >> 2) & 3;
            playerWork[i].nutBits.speed = (multiSaveBlock.nutBits[i] >> 4) & 3;
        }
        gameState.score = multiSaveBlock.score;
        gameState.reviveCount = multiSaveBlock.reviveCount;
    } else {
        for (i = 0; i < 4; i++) {
            multiSaveBlock.counters[i] = gameState.playerCounters[i];
            multiSaveBlock.kakeraCount[i] = gameState.kakeraCount[i];
            multiSaveBlock.heldItems[i] = gameState.heldItems[i];
            multiSaveBlock.health[i] = gameState.health[i];
            multiSaveBlock.maxHearts[i] = gameState.maxHearts[i];
            multiSaveBlock.nutBits[i] = playerWork[i].nutBits.power | (playerWork[i].nutBits.defense << 2) | (playerWork[i].nutBits.speed << 4);
        }
        multiSaveBlock.score = gameState.score;
        multiSaveBlock.reviveCount = gameState.reviveCount;
    }
    affineSlotUsedMask = data_0212c540.flags = 0;
    markerTarget = 0;
    DispReset();
    RandomSetInit();
    ClearWorkBuffer();
    Scene_ResetOverlayState();
    MessageInitialize();
    TelopInitialize();
    MIi_CpuClearFast(0, hudTileMap, 0x1000);
    CalcHeartLevel();
    StopBlockInit();
    PlWorkReset();
    taskStep++;
    ChangeSubTask(6);
}

void multiplay_sync(void) {
    switch (taskSubStep) {
    case 0:
        ComRequest(4);
        taskSubStep++;
        break;
    case 1:
        if (WXC_GetStateCode() != 1) {
            return;
        }
        savedRandomSeed = randomSeed;
        taskStep++;
        taskSubStep = 0;
        break;
    }
}

void multiplay_makemap(void) {
    multiplayMakemapTable[taskSubStep]();
}
