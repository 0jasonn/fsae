#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "types.h"

// setKnifeSaveData4S (0x020284d4): stores the two words of save slot index and the byte c of its entry.
void setKnifeSaveData4S(u8 index, u32 a, u32 b, u8 c) {
    GameSlot *slot;

    gameState.slots[index].flags = a;
    slot = &gameState.slots[index];
    slot->word4 = b;
    gameState.slotWords[index].stageProgress = c;
}
