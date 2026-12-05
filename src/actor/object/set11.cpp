#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set11.h"

// Set11 actor (module set11). Address -> name:
//   0x020635bc Set11 (original name)


void Set11(Entity *e) {
    data_020d9f70[e->action](e);
}
