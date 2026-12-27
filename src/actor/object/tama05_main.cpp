#include "engine/functions.h"
#include "engine/player.h"
#include "ui/stagesel_common.h"
#include "global.h"
#include "actor/object/tama04_2.h"

extern "C" {
void Tama05(Entity *e);
}

// Removes the actor on a contact (with a hit effect for a player with status bit 0x80, and for type 3) or when its
// parent is dead; otherwise runs the current action.
void Tama05(Entity *e) {
    if (e->contactFlags & 0x80) {
        if ((e->type == 3 && e->contactFlags != 0x80) ||
            (e->contactedEntity != NULL && e->contactedEntity->objKind == 1 &&
             (playerWork[e->contactedEntity->type].statusFlags & 0x80))) {
            Entity *effect = GetSetWork(0xf, 0xd, 0);
            if (effect != NULL) {
                ObjPosCopy(e, effect);
            }
        }
        PutObjWork(e);
        return;
    }
    if (e->parent == NULL || e->parent->health != 0) {
        tama05_actions[e->action](e);
    } else {
        PutObjWork(e);
    }
}
