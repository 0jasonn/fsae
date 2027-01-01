#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "global.h"

static const u8 tama0e_dropItems[] = {0, 0, 2, 3, 7, 0, 1, 2};
static const u8 tama0e_hitbox[] = {0, 0, 0, 0, 0, 0, 2, 2};

// Tama0e (0x0207d10c): starts on its first action; a hard contact (damage above 6) bursts it (HajikeSet), spawns a
// child until the game frame counter reaches 0x8ca0 and removes it. Otherwise it is removed when it touches a wall.
void Tama0e(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->hitbox = tama0e_hitbox;
        InitAnimationForceUpdate(e, (e->direction >> 2) + 0xb);
    }
    if ((e->contactFlags & 0x80) && e->contactedEntity->attackDamage > 6) {
        HajikeSet(e);
        if (gameState.frameCount < 0x8ca0) {
            Entity *child = GetSetWork(0, tama0e_dropItems[Random() & 7], 1);
            if (child != NULL) {
                ObjPosCopy(e, child);
            }
        }
        PutObjWork(e);
        return;
    }
    tamaMove2(e);
    if (e->wallFlags != 0) {
        PutObjWork(e);
    }
}
