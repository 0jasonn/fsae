#include "engine/functions.h"
#include "global.h"

// pleasewait, 0x0206d7dc: the "please wait" blinker. The first frame it sets up its sprite and moves 8 pixels
// down-right; afterwards it shows itself while subtimer is set and flips subtimer every 17 frames.
void pleasewait(Entity *e) {
    if (e->action == 0) {
        e->spriteSettings.oamPriority = 0;
        e->action++;
        e->spriteIndex = 0x4e;
        e->spriteSettings.drawList = 0;
        e->drawFlags.sortPriority = 3;
        e->tileLo = 0x80;
        e->x.HALF.HI += 8;
        e->y.HALF.HI += 8;
        e->timer = 0;
        e->subtimer = 0;
        e->spriteSettings.draw = 0;
    }
    e->spriteSettings.palette = 0;
    if (0 != e->subtimer) {
        e->spriteSettings.draw = 2;
    } else {
        e->spriteSettings.draw = 0;
    }
    e->timer++;
    if (e->timer > 0x10) {
        e->subtimer ^= 1;
        e->timer = 0;
    }
}
