#include "engine/functions.h"
#include "engine/player.h"

// Clearing of the power-ups.

extern "C" {
void ClearNut(void);
}

// Clears the power, defense and speed power-ups of both players, only outside wireless play.
void ClearNut(void) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) return;
    playerWork[1].nutBits.speed = 0;
    playerWork[1].nutBits.defense = playerWork[1].nutBits.speed;
    playerWork[1].nutBits.power = playerWork[1].nutBits.defense;
    playerWork[0].nutBits.speed = playerWork[1].nutBits.power;
    playerWork[0].nutBits.defense = playerWork[0].nutBits.speed;
    playerWork[0].nutBits.power = playerWork[0].nutBits.defense;
}
