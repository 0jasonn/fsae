#include "engine/functions.h"
#include "engine/player.h"
#include "game/droptable.h"
#include "global.h"

// CalcItemLevel (0x0207c26c): picks the item level of the players. In a single-player game one random byte below 8
// gives level 1 or 2 (by its low bit), otherwise 0, for both slots. In a wireless game each player's rupee gain is
// compared with the thresholds of the current row; the number of thresholds reached (at most 7) is the level.
void CalcItemLevel(void) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        u32 value = Random() & 0xff;
        u8 level;
        if (value < 8) {
            level = (value & 1) + 1;
        } else {
            level = 0;
        }
        gameState.itemLevel[0] = gameState.itemLevel[1] = level;
        return;
    }
    u8 player;
    for (player = 0; player < gameState.playerCount; player++) {
        int gain = CalcRupeeDiff(player);
        const u16 *threshold = &itemLevelThresholds[gameState.stageNo * 8];
        u8 level = 0;
        do {
            if (threshold[0] > gain) {
                break;
            }
            level++;
            threshold++;
        } while (level < 7);
        if (level > 7) {
            level = 7;
        }
        gameState.itemLevel[player] = level;
    }
}
