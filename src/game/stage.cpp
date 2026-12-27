#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "game/stage.h"

// Stage choice helpers (module stage).

// Sets periodicFlag (0x81) on every third phase (phaseTimer % 3 == 2), else clears it, and returns whether it is set.
BOOL isBossFloor(void) {
    gameState.periodicFlag = (gameState.phaseTimer % 3 == 2) ? 0x81 : 0;
    return gameState.periodicFlag != 0;
}

// Picks a random stageNo from 0 to 3 that differs from the current one.
void shuffleStage(void) {
    u8 oldIndex = gameState.stageNo;
    u8 newIndex;
    do {
        newIndex = Random() & 3;
        gameState.stageNo = newIndex;
    } while (newIndex == oldIndex);
}
