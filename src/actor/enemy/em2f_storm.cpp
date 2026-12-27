#include "engine/functions.h"
#include "actor/enemy/em2f.h"
#include "global.h"

// Actor em2f (Vaati): the storm ring, path picking and helpers shared with its parts.

// Creates the eight bullets of the storm ring. Which of them get a player's colour (type) comes from a bit table row
// picked at random for the vital level.
#pragma opt_common_subs off
void stormGetTama(Entity *e) {
    u16 i;
    u32 rnd;
    const u8 *bits;
    Entity *tama;
    rnd = Random();
    bits = (rnd % 3) + (gufuVitalCheck(e) << 2) + em2f_stormPlayerBits;
    for (i = 0; i < 8; i++) {
        tama = GetTamaWork(0x10);
        if (tama != NULL) {
            tama->type = ReadBit(bits, i) ? Random() % gameState.playerCount + 1 : 0;
            tama->direction = i << 5;
            tama->parent = e;
            ObjPosCopy(e, tama);
        }
    }
}
#pragma opt_common_subs reset

// Picks one of two flight paths for the storm attack and takes its first point.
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
    V(e)->stormAngle += (u8)(s8)V(e)->stormDir;
    index = V(e)->attackCounter;
    V(e)->stormTimer = ((trigTable[index] << 5) >> 8) + 0x20;
    V(e)->attackCounter = (index + 1) & 0x7f;
}

// Picks one of four flight paths for the third attack and takes its first point.
void getFiveMoveInfo(Entity *e) {
    V(e)->pathCursor = em2f_fivePaths[Random() & 3];
    V(e)->targetX = *V(e)->pathCursor++;
    V(e)->targetY = *V(e)->pathCursor++;
    e->direction = *V(e)->pathCursor++;
    V(e)->pathWait = 0x80;
}

// Returns how far Vaati is worn down: 0, 1 or 2, by health against the difficulty's two limits.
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

// Holds all players and makes them ignore the floor under them for a frame.
void gufuBindPls(void) {
    for (u8 i = 0; i < gameState.playerCount; i++) {
        playerWork[i].floorIgnoreTimer = 1;
    }
    BindPlayers();
}
