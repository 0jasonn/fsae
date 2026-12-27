#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// heart_areaCheck, 0x0206b000 (original areaCheck(OBJ_WORK_*)): 1 if the entity is in the area of any connected player.
int heart_areaCheck(Entity *e) {
    u16 i;
    i = 0;
    if ((s32)gameState.playerCount > 0) {
        do {
            if (CheckEntityTouch(e, playerWork[i].entity)) {
                return 1;
            }
            i++;
        } while ((s32)gameState.playerCount > (s32)i);
    }
    return 0;
}
