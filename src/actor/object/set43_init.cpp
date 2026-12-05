#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"
#include "actor/object/set43.h"

// set43_init, 0x0206c8b0: sets up the wind/current area from the type bits: counter, map cell attribute pointer, speed,
// direction, and the area rectangle (a 0x10 wide strip in front of the actor).
void set43_init(Entity *e) {
    u8 type;
    Vars_Set43 *v = VARS(Vars_Set43, e);
    BG_BUFF_ *bg;

    e->spriteSettings.b0 = 1;
    v->savedCounter = 0x3c * e->timer;
    v->waitCounter = v->savedCounter;
    e->timer = 0x10;
    e->subtimer = 0;
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    v->cellAttr = &bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    v->limit = (e->type >> 4) & 3;
    e->speed = data_020dab6c[v->limit];
    if ((e->type & 8) == 0) {
        e->action = 2;
    } else {
        e->action = 1;
        v->typeBits = ParseTypeBits(e->type2);
    }
    type = e->type;
    v->flag = (type >> 6) & 1;
    v->reverse = (type >> 2) & 1;
    e->type = 3 & type;
    e->direction = ((e->type) ^ 2) << 3;
    InitAnimationForceUpdate(e, e->type << 2);
    switch (e->type) {
    case 0:
    case 2:
        v->areaX = e->x.HALF.HI - 0x10;
        v->areaY = e->y.HALF.HI;
        v->areaWidth = 0x20;
        break;
        break;
    case 1:
    case 3:
        v->areaX = e->x.HALF.HI;
        v->areaY = e->y.HALF.HI - 0x10;
        v->areaHeight = 0x20;
    }
}
