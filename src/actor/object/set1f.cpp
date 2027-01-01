#include "engine/functions.h"
#include "actor/object/set1f.h"
#include "global.h"
#include "actor/object/object_handlers.h"
#include "engine/irq.h"

// Set object 0x1f (module set1f): a sprite that bobs up and down.

// Added to tileLo, by type
static u8 set1f_typeOffset[] = {0, 0, 4, 16, 24, 0, 32, 8, 36, 12, 28, 0, 52, 40, 44, 48, 20, 0, 0, 0};
static EntityFunc set1f_actions[] = {set1f_init, set1f_move}; // handler of every action

// Runs the handler of the current action.
void Set1f(Entity *e) {
    set1f_actions[e->action](e);
}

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

// Every 8 frames takes the next height from set1f_zTable.
void set1f_move(Entity *e) {
    static s8 set1f_zTable[] = {0, 1, 2, 3, 3, 2, 1, 0}; // height offsets, cycled by timer

    if ((frameState.frameCount & 7) == 0) {
        e->timer++;
        e->z.HALF.HI = set1f_zTable[e->timer & 7] - 8;
    }
}
