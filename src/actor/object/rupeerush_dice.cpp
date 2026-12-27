#include "engine/functions.h"
#include "global.h"
#include "actor/object/rupeerush_dice.h"

// Dice of the rupee rush: reading it.

// Returns the next value of the shuffled dice and advances the cursor, wrapping after 15.
u8 getRupeeRushDiceIndex(void) {
    u8 *dice = rupeeRushDice;
    u8 index = rupeeRushState++;
    u8 result = dice[index];
    if (rupeeRushState >= 0xf) {
        rupeeRushState = 0;
    }
    return result;
}
