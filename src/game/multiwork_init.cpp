#include "engine/functions.h"
#include "engine/player.h"
#include "game/multiplay.h"
#include "game/clearkey_level.h"

// Sets the game mode and gives every player the values a new run starts with.
static inline void SetStartValues(u8 mode) {
    gameState.gameMode = mode;
    gameState.heldItems[0] = gameState.heldItems[1] = gameState.heldItems[2] = gameState.heldItems[3] = 9;
    gameState.health[0] = gameState.health[1] = gameState.health[2] = gameState.health[3] = 0x28;
    gameState.maxHearts[0] = gameState.maxHearts[1] = gameState.maxHearts[2] = gameState.maxHearts[3] = 6;
    gameState.currentBgmId = 0xffff;
}

// MultiWorkInit() (0x02049654): resets the game state block for a new run, keeping the header word, the enemy type
// flags, the per-slot save words, the mode-5/6 floor and byte 0x8e, and clears the saved multiplay record.
#pragma opt_dead_code off
void MultiWorkInit(void) {
    int i;
    u32 savedHeader;
    u8 savedSlotWords[0x10];
    s8 savedFlags[0x20];
    u8 savedUnk8e;
    u8 savedFloor;

    savedHeader = *(u32 *)&gameState;
    savedUnk8e = gameState.themeNo;
    if ((u8)(gameState.stageNo + 0xfb) <= 1) {
        savedFloor = gameState.floorNo;
    }
    MIi_CpuCopy32(gameState.slotWords, savedSlotWords, 0x10);
    MIi_CpuCopy32(gameState.slots, savedFlags, 0x20);
    MIi_CpuClear32(0, &gameState, 0xa0);
    *(u32 *)&gameState = savedHeader;
    MIi_CpuCopy32(savedFlags, gameState.slots, 0x20);
    gameState.level = ClearKeyLevelCheck();
    SetStartValues(gameState.active != 0 ? 4 : gameState.stageNo);
    if (gameState.difficulty != 0) {
        gameState.stageNo = Random() & 3;
    }
    MIi_CpuCopy32(savedSlotWords, gameState.slotWords, 0x10);
    gameState.themeNo = savedUnk8e;
    if ((u8)(gameState.stageNo + 0xfb) <= 1) {
        gameState.floorNo = savedFloor;
    }
    gameState.radarFlags = 1;
    for (i = 0; i < 4; i++) {
        multiSaveBlock.counters[i] = 0;
        multiSaveBlock.kakeraCount[i] = 0;
        multiSaveBlock.heldItems[i] = 9;
        multiSaveBlock.health[i] = 0x28;
        multiSaveBlock.maxHearts[i] = 6;
        multiSaveBlock.nutBits[i] = 0;
    }
    multiSaveBlock.score = 0;
    multiSaveBlock.reviveCount = 0;
}
