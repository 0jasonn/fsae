#include "engine/functions.h"
#include "global.h"
#include "actor/object/zfade.h"

// Actor set3a: runs its state handlers until the Zelda fade flag is set.

extern const EntityFunc set3a_actions[]; // set3a_actions, indexed by e->action

// Removes the actor when zeldaFadeFlag is 1, else runs the handler of the current action.
void Set3a(Entity *e) {
    if (zeldaFadeFlag == 1) {
        PutObjWork(e);
        return;
    }
    set3a_actions[e->action](e);
}
