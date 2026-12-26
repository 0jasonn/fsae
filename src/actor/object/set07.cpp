#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"

// Set07 actor (module set07). Address -> name:
//   0x02061494 Set07 (original name)

extern const EntityFunc set07_actions[]; // indexed by e->action

void Set07(Entity *e) {
    set07_actions[e->action](e);
}
