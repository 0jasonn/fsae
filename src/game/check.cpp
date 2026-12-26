#include "engine/functions.h"
#include "game/check.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"

// Check tables (module check). Original names from the debug build: CheckInit, CheckPlsSet (both plain).

// One 0x90-byte slot of the check table checkSlots: a link word (rotated by CheckInit) and a flag byte.
typedef struct CheckSlot {
    u8 unk_00[8];
    u32 link;
    u8 flag;
    u8 unk_0d[0x83];
} CheckSlot;

extern CheckSlot checkSlots[16];
extern void *checkListHead;


// Clears the flag of all 16 slots, then rotates the link words by the player count (swaps for 2, rotations for 3 and 4).
void CheckInit(void) {
    u32 saved;

    checkSlots[0].flag = 0;
    checkSlots[1].flag = 0;
    checkSlots[2].flag = 0;
    checkSlots[3].flag = 0;
    checkSlots[4].flag = 0;
    checkSlots[5].flag = 0;
    checkSlots[6].flag = 0;
    checkSlots[7].flag = 0;
    checkSlots[8].flag = 0;
    checkSlots[9].flag = 0;
    checkSlots[10].flag = 0;
    checkSlots[11].flag = 0;
    checkSlots[12].flag = 0;
    checkSlots[13].flag = 0;
    checkSlots[14].flag = 0;
    checkSlots[15].flag = 0;
    switch (gameState.playerCount) {
    case 2:
        saved = checkSlots[0].link;
        checkSlots[0].link = checkSlots[1].link;
        checkSlots[1].link = saved;
        break;
    case 3:
        saved = checkSlots[0].link;
        checkSlots[0].link = checkSlots[1].link;
        checkSlots[1].link = checkSlots[2].link;
        checkSlots[2].link = saved;
        break;
    case 4:
        saved = checkSlots[0].link;
        checkSlots[0].link = checkSlots[1].link;
        checkSlots[1].link = checkSlots[2].link;
        checkSlots[2].link = checkSlots[3].link;
        checkSlots[3].link = saved;
        break;
    }
}

// Passes the entities of players 1 to 3 to AddCheckSlot while they exist, after setting up the list head of checkSlots.
void CheckPlsSet(void) {
    Entity *first;

    MemClearFast(checkSlots, 0x900);
    ((u32 *)checkSlots)[0] = (u32)checkSlots;
    first = playerWork[0].entity;
    ((u32 *)checkSlots)[1] = (u32)checkSlots;
    checkListHead = checkSlots;
    ((u32 *)checkSlots)[2] = (u32)first;
    if (playerWork[1].entity == NULL) {
        return;
    }
    AddCheckSlot(playerWork[1].entity);
    if (playerWork[2].entity == NULL) {
        return;
    }
    AddCheckSlot(playerWork[2].entity);
    if (playerWork[3].entity == NULL) {
        return;
    }
    AddCheckSlot(playerWork[3].entity);
}
