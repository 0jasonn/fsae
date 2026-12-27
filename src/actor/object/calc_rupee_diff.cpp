#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// Rupee difference between the players (CalcRupeeDiff).

// Returns how many rupees player index is behind the richest player (0 when nobody has more).
int CalcRupeeDiff(u8 index) {
    u32 base = gameState.rupees[index];
    int best = 0;
    s8 i;
    for (i = 3; i >= 0; i--) {
        int diff = gameState.rupees[i] - base;
        if (diff > best) {
            best = diff;
        }
    }
    return best;
}
