#include "engine/functions.h"
#include "engine/player.h"
#include "engine/entity.h"
#include "global.h"

// Score ranks and two checks of the player's slot flags (module rank).

// Returns gameState.level (1 to 3) when the score has reached its target for that level (1000, 3000 or 5000), else 0.
int RankCheck(void) {
    switch (gameState.level) {
        case 1:
            if (gameState.score >= 0x3e8) {
                return 1;
            }
        case 2:
            if (gameState.score >= 0xbb8) {
                return 2;
            }
        case 3:
            if (gameState.score >= 0x1388) {
                return 3;
            }
    }
    return 0;
}

// Returns whether bit 1 of the slot flags of the player is set (kaitengiri = spin attack).
BOOL CheckCubeKaitengiri(Entity *e) {
    return (gameState.slots[e->type].flags & 2) != 0;
}

// Returns whether bit 0 of the slot flags of the player is set (ken beam = sword beam).
BOOL CheckKenBeam(Entity *e) {
    return (gameState.slots[e->type].flags & 1) != 0;
}
