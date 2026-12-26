#include "engine/functions.h"
#include "global.h"
#include "actor/object/zfade.h"

// Set3a actor (module set3a). Address -> name:
//   0x0205b730 Set3a (original name), dispatches on e->action through set3a_actions, PutObjWork while the fade is flagged

extern const EntityFunc set3a_actions[]; // set3a_actions, indexed by e->action

void Set3a(Entity *e) {
    if (zeldaFadeFlag == 1) {
        PutObjWork(e);
        return;
    }
    set3a_actions[e->action](e);
}
