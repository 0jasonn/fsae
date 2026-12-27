#include "engine/functions.h"
#include "global.h"
#include "actor/object/set1f.h"
#include "actor/object/object_handlers.h"
#include "engine/irq.h"

// Set object 0x1f (module set1f): the bobbing.

// Every 8 frames takes the next height from set1f_zTable.
void set1f_move(Entity *e) {
    if ((frameState.frameCount & 7) == 0) {
        e->timer++;
        e->z.HALF.HI = set1f_zTable[e->timer & 7] - 8;
    }
}
