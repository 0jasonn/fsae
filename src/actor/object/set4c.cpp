#include "engine/functions.h"
#include "global.h"
#include "actor/object/set4c.h"

// Set4c actor (module set4c). Address -> name:
//   0x0205e3b8 Set4c (original name)
//   (set4c_init at 0x0205e3d4 is in the next unit)


void Set4c(Entity *e) {
    data_020d8db0[e->action](e);
}
