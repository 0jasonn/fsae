#include "engine/functions.h"
#include "game/check.h"
#include "global.h"
#include "types.h"
#include "engine/player.h"

// The collision check tables.

// Empties the candidate lists of all 16 slots, then rotates the player entities in the first slots (swaps 2, rotates 3 or 4), so
// that no player is always checked first.
void CheckInit(void) {
    Entity *saved;

    checkSlots[0].count = 0;
    checkSlots[1].count = 0;
    checkSlots[2].count = 0;
    checkSlots[3].count = 0;
    checkSlots[4].count = 0;
    checkSlots[5].count = 0;
    checkSlots[6].count = 0;
    checkSlots[7].count = 0;
    checkSlots[8].count = 0;
    checkSlots[9].count = 0;
    checkSlots[10].count = 0;
    checkSlots[11].count = 0;
    checkSlots[12].count = 0;
    checkSlots[13].count = 0;
    checkSlots[14].count = 0;
    checkSlots[15].count = 0;
    switch (gameState.playerCount) {
    case 2:
        saved = checkSlots[0].entity;
        checkSlots[0].entity = checkSlots[1].entity;
        checkSlots[1].entity = saved;
        break;
    case 3:
        saved = checkSlots[0].entity;
        checkSlots[0].entity = checkSlots[1].entity;
        checkSlots[1].entity = checkSlots[2].entity;
        checkSlots[2].entity = saved;
        break;
    case 4:
        saved = checkSlots[0].entity;
        checkSlots[0].entity = checkSlots[1].entity;
        checkSlots[1].entity = checkSlots[2].entity;
        checkSlots[2].entity = checkSlots[3].entity;
        checkSlots[3].entity = saved;
        break;
    }
}

// Passes the entities of players 1 to 3 to AddCheckSlot while they exist, after setting up the list head of checkSlots.
void CheckPlsSet(void) {
    Entity *first;

    MemClearFast(checkSlots, 0x900);
    checkSlots[0].prev = checkSlots;
    first = playerWork[0].entity;
    checkSlots[0].next = checkSlots;
    checkListHead = checkSlots;
    checkSlots[0].entity = first;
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
