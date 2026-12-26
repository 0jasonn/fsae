// ClearNut (0x020295a4): PlayerData +0x3e is a byte of four 2-bit counters (nutBits); ClearNut clears power/defense/speed of player 1 and copies the zero into the same fields of player 0.
#include "engine/functions.h"
#include "engine/player.h"

extern "C" {
void ClearNut(void);
}

void ClearNut(void) {
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) return;
    playerWork[1].nutBits.speed = 0;
    playerWork[1].nutBits.defense = playerWork[1].nutBits.speed;
    playerWork[1].nutBits.power = playerWork[1].nutBits.defense;
    playerWork[0].nutBits.speed = playerWork[1].nutBits.power;
    playerWork[0].nutBits.defense = playerWork[0].nutBits.speed;
    playerWork[0].nutBits.power = playerWork[0].nutBits.defense;
}
