#include "actor/object/ssel_tobira_api.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

typedef struct SselTobiraPos {
    u16 v[3];
} SselTobiraPos;
extern const SselTobiraPos sselTobira_yPositions; // y position per door
extern const SselTobiraPos sselTobira_xPositions; // x position per door

// ssel_tobira_init (0x0206f190): stage select door. Places it and picks its animation from the flags of the players; the
// third door depends on the keys and on what all players have reached.
void ssel_tobira_init(Entity *e) {
    SselTobiraPos xTable = sselTobira_xPositions;
    SselTobiraPos yTable = sselTobira_yPositions;
    int offset = 0;
    int n = 0;
    e->action++;
    e->y.HALF.HI = yTable.v[e->type2];
    e->timer = 0;
    e->x.HALF.HI = xTable.v[e->type2];
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.palette = 0;
    e->spriteSettings.draw = 0;
    switch (e->type2) {
    case 0:
        if (gameState.slots[0].flags & 0x40000) {
            offset = 1;
        }
        if (gameState.slots[0].flags & 0x80000) {
            offset = 2;
        }
        break;
    case 1:
        if (gameState.slots[0].flags & 0x2000) {
            offset = 1;
        }
        if (gameState.slots[0].flags & 0x4000) {
            offset = 2;
        }
        break;
    case 2:
        offset = ClearKeyCheck();
        offset--;
        for (int i = 0; i < gameState.playerCount; i++) {
            if (gameState.slots[i].flags & 0x1000000) {
                n++;
            }
        }
        if (n == gameState.playerCount) {
            offset = 8;
            break;
        }
        n = 0;
        for (int j = 0; j < gameState.playerCount; j++) {
            if (gameState.slots[j].flags & 0x800000) {
                n++;
            }
        }
        if (n == gameState.playerCount) {
            offset += 5;
            break;
        }
        n = 0;
        for (int k = 0; k < gameState.playerCount; k++) {
            if (gameState.slots[k].flags & 0x8) {
                n++;
            }
        }
        if (n == gameState.playerCount) {
            offset += 3;
        }
        break;
    }
    InitAnimationForceUpdate(e, e->type + offset);
}
