#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"
#include "actor/object/set07.h"

// set07_init (0x020614b0): sets up a sliding block of size type (0 = one cell, 1..3 = 2x2..4x4 cells): moves it by
// type * 8 pixels (the half block size), picks its hitbox and animation and registers every cell it covers with
// blockRewCell. The sound depends on the block size
void set07_init(Entity *e) {
    int cell;
    u16 offset;

    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    e->action = 1;
    e->timer = 0x20;
    e->speed = 0x80;
    offset = (u16)(e->type << 3);
    cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | ((e->y.HALF.HI - mapState.originY) >> 4 << 6));
    e->x.HALF.HI += offset;
    e->y.HALF.HI += offset;
    e->hitbox = set07_hitboxes[e->type];
    if (e->type != 1) {
        InitAnimationForceUpdate(e, 0);
    } else {
        InitAnimationForceUpdate(e, 1);
    }
    switch (e->type) {
    case 1:
        blockRewCell(cell, e);
        blockRewCell(cell + 1, e);
        blockRewCell(cell + 0x40, e);
        blockRewCell(cell + 0x41, e);
        break;
    case 2:
        blockRewCell(cell, e);
        blockRewCell(cell + 1, e);
        blockRewCell(cell + 2, e);
        blockRewCell(cell + 0x40, e);
        blockRewCell(cell + 0x41, e);
        blockRewCell(cell + 0x42, e);
        blockRewCell(cell + 0x80, e);
        blockRewCell(cell + 0x81, e);
        blockRewCell(cell + 0x82, e);
        break;
    case 3:
        blockRewCell(cell, e);
        blockRewCell(cell + 1, e);
        blockRewCell(cell + 2, e);
        blockRewCell(cell + 3, e);
        blockRewCell(cell + 0x40, e);
        blockRewCell(cell + 0x41, e);
        blockRewCell(cell + 0x42, e);
        blockRewCell(cell + 0x43, e);
        blockRewCell(cell + 0x80, e);
        blockRewCell(cell + 0x81, e);
        blockRewCell(cell + 0x82, e);
        blockRewCell(cell + 0x83, e);
        blockRewCell(cell + 0xc0, e);
        blockRewCell(cell + 0xc1, e);
        blockRewCell(cell + 0xc2, e);
        blockRewCell(cell + 0xc3, e);
        break;
    default:
        blockRewCell(cell, e);
        break;
    }
    if (e->type != 0) {
        EnqueueSFX(0x15);
    } else {
        EnqueueSFX(0x22c);
    }
}
