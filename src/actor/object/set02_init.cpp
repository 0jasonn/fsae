#include "engine/functions.h"
#include "global.h"
#include "actor/object/set02.h"

// set02_init, 0x0205a0d0: shows the actor, takes its position, speed and sprite bits from the setup table of its type.
// Types 8 and 9 start at a random place instead (the initial y goes to subtimer); type2 != 0 shifts x by 0x100.
void set02_init(Entity *e) {
    Set02Setup *setup;
    e->spriteSettings.b0 = 2;
    e->direction = 8;
    e->action++;
    InitAnimationForceUpdate(e, e->type);
    setup = &set02_setupTable[e->type];
    e->x.HALF.HI = setup->x;
    e->y.HALF.HI = setup->y;
    e->speed = setup->speed;
    e->spriteSettings.b14 = setup->bitsA;
    e->spriteSettings.b30 = setup->bitsB;
    if ((u8)(e->type + 0xf8) <= 1) {
        e->x.HALF.HI = Random() & 0xff;
        e->y.HALF.HI = (Random() & 0x1f) + 0x70;
        e->subtimer = e->y.HALF.HI;
        e->timer = Random() & 0xf;
    }
    if (e->type2 != 0) {
        e->x.HALF.HI += 0x100;
    }
}
