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
    gameState.unk_26 = 0xffff;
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
    savedUnk8e = gameState.unk_8e;
    if ((u8)(gameState.unk_01 + 0xfb) <= 1) {
        savedFloor = gameState.unk_48;
    }
    MIi_CpuCopy32(gameState.slotWords, savedSlotWords, 0x10);
    MIi_CpuCopy32(gameState.slots, savedFlags, 0x20);
    OSi_CpuClear32(0, &gameState, 0xa0);
    *(u32 *)&gameState = savedHeader;
    MIi_CpuCopy32(savedFlags, gameState.slots, 0x20);
    gameState.level = ClearKeyLevelCheck();
    SetStartValues(gameState.active != 0 ? 4 : gameState.unk_01);
    if (gameState.difficulty != 0) {
        gameState.unk_01 = Random() & 3;
    }
    MIi_CpuCopy32(savedSlotWords, gameState.slotWords, 0x10);
    gameState.unk_8e = savedUnk8e;
    if ((u8)(gameState.unk_01 + 0xfb) <= 1) {
        gameState.unk_48 = savedFloor;
    }
    gameState.unk_6d = 1;
    for (i = 0; i < 4; i++) {
        data_0212c5ec.counters[i] = 0;
        data_0212c5ec.flag68[i] = 0;
        data_0212c5ec.timer58[i] = 9;
        data_0212c5ec.timer60[i] = 0x28;
        data_0212c5ec.maxHearts[i] = 6;
        data_0212c5ec.nutBits[i] = 0;
    }
    data_0212c5ec.score = 0;
    data_0212c5ec.unk_50 = 0;
}
