#include "engine/functions.h"
#include "actor/object/set1f.h"
#include "global.h"

// set1f_init, 0x02059fd8: shows the actor, takes its sprite palette from the cockpit table, offsets tileLo by the
// type and lifts the actor 4 pixels.
void set1f_init(Entity *e) {
    s32 one = 1;
    e->spriteSettings.draw = 1;
    e->action++;
    e->spriteSettings.shadowType = 1;
    e->groundFxOffsetY = one;
    e->spriteSettings.palette = Cockpit_GetTableByte(e->type);
    e->tileLo += set1f_typeOffset[e->type];
    e->z.HALF.HI = one - 5;
}
