#include "engine/functions.h"
#include "global.h"

// Connect screen actors (module connect): the picture in the middle (connect_agb) and the button (connect_btn.cpp).

// Sets up the picture in the middle of the connect screen (sprite 0x9f) on its first frame, then does nothing.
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
