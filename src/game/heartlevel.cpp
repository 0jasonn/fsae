#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "types.h"

// The heart level of a stage.

// Level table: one row of four bytes per level, one table per pick index
extern const u8 *const data_02117a0c[];

extern "C" void CalcHeartLevel(void);
// Sets gameState.heartLevel from the stage's table: the row is the level (one more when every player has fieldBits
// 0x3f), the column a tier of the lowest counter among the players.
void CalcHeartLevel(void) {
    u8 playerCount;
    u8 level;
    u8 i;
    u16 minCounter;
    u8 j;
    u8 tier;
    const u8 *row;

    level = gameState.level - 1;
    playerCount = gameState.playerCount;
    i = 0;
    while (i < playerCount) {
        if (gameState.slots[i].fieldBits != 0x3f) {
            break;
        }
        i++;
    }
    if (i == playerCount) {
        level++;
    }

    minCounter = 0xffff;
    for (j = 0; j < playerCount; j++) {
        if (minCounter > gameState.slots[j].counter) {
            minCounter = gameState.slots[j].counter;
        }
    }

    if (minCounter == 0) {
        tier = 0;
    } else if (minCounter < 6) {
        tier = 1;
    } else if (minCounter < 0xb) {
        tier = 2;
    } else {
        tier = 3;
    }

    row = data_02117a0c[gameState.stageNo] + level * 4;
    gameState.heartLevel = row[tier];
}
