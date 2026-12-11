#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"

// Set0b lift state and the Set0c dispatcher (modules set0b and set0c). Address -> name:
//   0x02057fcc set0b_lift (original name)
//   0x02057fec Set0c (original name)

void set0b_lift(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}

void Set0c(Entity *e) {
    data_020d8860[e->action](e);
}
