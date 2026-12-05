#include "engine/functions.h"
#include "actor/object/set1f.h"
#include "global.h"

// set1f_init, 0x02059fd8: shows the actor, takes its sprite palette from the cockpit table, offsets unk_20 by the
// type and lifts the actor 4 pixels.
void set1f_init(Entity *e) {
    s32 one = 1;
    e->spriteSettings.b0 = 1;
    e->action++;
    e->spriteSettings.b4 = 1;
    e->unk_2e = one;
    e->spriteSettings.b16 = Cockpit_GetTableByte(e->type);
    e->unk_20 += set1f_typeOffset[e->type];
    e->z.HALF.HI = one - 5;
}
