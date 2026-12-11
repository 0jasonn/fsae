#include "engine/functions.h"
#include "actor/enemy/em2f.h"
#include "global.h"

// Actor em2f (storm movement and the gufu helpers): getStormMoveInfo, stormMove, getFiveMoveInfo, gufuVitalCheck,
// gufuBindPls.

void getStormMoveInfo(Entity *e) {
    V(e)->pathCursor = em2f_stormPaths[Random() & 1];
    V(e)->targetX = *V(e)->pathCursor++;
    V(e)->targetY = *V(e)->pathCursor++;
    e->direction = *V(e)->pathCursor++;
    V(e)->pathWait = 0x80;
}

// stormMove (0x02038414): one step of the storm swing, adds the swing direction to the angle byte and sets the storm timer
// from the rising part of the sine table; the counter wraps at 0x80.
void stormMove(Entity *e) {
    s32 index;
    V(e)->unk_73 += (u8)(s8)V(e)->stormDir;
    index = V(e)->attackCounter;
    V(e)->stormTimer = ((trigTable[index] << 5) >> 8) + 0x20;
    V(e)->attackCounter = (index + 1) & 0x7f;
}

void getFiveMoveInfo(Entity *e) {
    V(e)->pathCursor = em2f_fivePaths[Random() & 3];
    V(e)->targetX = *V(e)->pathCursor++;
    V(e)->targetY = *V(e)->pathCursor++;
    e->direction = *V(e)->pathCursor++;
    V(e)->pathWait = 0x80;
}

int gufuVitalCheck(Entity *e) {
    u8 hp = e->health;
    u8 difficulty = gameState.difficulty;
    int result = 0;
    if (((const u8 *)em2f_vitalThresholds)[difficulty * 2] > hp) {
        result = 1;
        if (((const u8 *)em2f_vitalThresholds)[difficulty * 2 + 1] > hp) {
            result = 2;
        }
    }
    return result;
}

void gufuBindPls(void) {
    for (u8 i = 0; i < gameState.playerCount; i++) {
        playerWork[i].unk_14 = 1;
    }
    BindPlayers();
}
