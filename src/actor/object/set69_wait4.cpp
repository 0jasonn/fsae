#include "engine/functions.h"
#include "global.h"
#include "actor/object/set66.h"

// type0_wait4 (0x02075e78): once bit 2 of the area flag word is set, waits out the timer, then shows the object,
// raises the next area flag and starts a red fade
#pragma opt_propagation off
void type0_wait4(Entity *e) {
    if (!(em12_typeMasks[0] & 4)) {
        return;
    }
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    u8 act = 0xb;
    u8 t = 0x78;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.draw = 1;
    e->action = act;
    e->timer = t;
    em12_typeMasks[0] = 8;
    SoundReq(0x20a);
    FadeSet(2, 4);
}
#pragma opt_propagation reset
