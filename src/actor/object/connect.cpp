#include "engine/functions.h"
#include "global.h"

// Connect screen actors (module connect). Address -> name:
//   0x0205a42c connect_agb (original name)
//   connect_btn at 0x0205a480 is in scratch/agentF/nonmatching/connect_btn.c

void connect_agb(Entity *e) {
    if (e->action != 0) {
        return;
    }
    e->action = 1;
    e->spriteIndex = 0x9f;
    e->tileLo = 0;
    e->spriteSettings.draw = 2;
    e->spriteSettings.tileHi = 3;
    e->x.HALF.HI = 0x78;
    e->y.HALF.HI = 0x48;
}
