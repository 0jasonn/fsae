#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "engine/map_state.h"
#include "actor/object/set07.h"

// Set object 7 (module set07): a sliding block of one to four cells on a side. It is an object while it moves and map
// cells again at the end.

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set07_anim0[] = {0, 255, 0, 0x80, 4, 0};
static const u8 set07_anim1[] = {1, 255, 0, 0x80, 4, 0};

static const u8 set07_hitbox1[] = {0, 0, 0, 0, 0, 0, 13, 12};
static const u8 set07_hitbox0[] = {0, 0, 0, 0, 0, 0, 5, 6};
static const u8 set07_hitbox2[] = {0, 0, 0, 0, 0, 0, 21, 20};
static const u8 set07_hitbox3[] = {0, 0, 0, 0, 0, 0, 29, 28};
extern const u8 *const set07_anims[] = {set07_anim0, set07_anim1};

static const EntityFunc set07_actions[] = {set07_init, set07_move}; // indexed by e->action
// Hitbox per block size (type)
static const u8 *const set07_hitboxes[] = {set07_hitbox0, set07_hitbox1, set07_hitbox2, set07_hitbox3};

// Runs the handler of the current action.
void Set07(Entity *e) {
    set07_actions[e->action](e);
}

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

// Slides until timer runs out, then writes the block back to the map.
void set07_move(Entity *e) {
    MoveDir(e);
    PushOutPlayers(e);
    e->timer--;
    if (e->timer == 0) {
        writeCell(e);
    }
}

// The cell position goes through an int parameter in the block arms (the ROM narrows it again at each call)
static inline void SetCell(Entity *e, u16 id, int pos) {
    RewCell(id, pos, e->layer);
}

// writeCell (0x02061818): writes the cells of the block back to the map at the position it reached and frees the object
void writeCell(Entity *e) {
    u16 cell;

    cell = (((e->x.HALF.HI - (u16)(e->type << 3) - mapState.originX) >> 4) |
                 ((e->y.HALF.HI - (u16)(e->type << 3) - mapState.originY) >> 4 << 6));
    switch (e->type) {
    case 1:
        SetCell(e, VARS(Vars_Set07, e)->cellId, cell);
        SetCell(e, 0x140, cell + 1);
        SetCell(e, 0x141, cell + 0x40);
        SetCell(e, 0x142, cell + 0x41);
        break;
    case 2:
        SetCell(e, VARS(Vars_Set07, e)->cellId, cell);
        SetCell(e, 0x143, cell + 1);
        SetCell(e, 0x140, cell + 2);
        SetCell(e, 0x145, cell + 0x40);
        SetCell(e, 0x147, cell + 0x41);
        SetCell(e, 0x146, cell + 0x42);
        SetCell(e, 0x141, cell + 0x80);
        SetCell(e, 0x144, cell + 0x81);
        SetCell(e, 0x142, cell + 0x82);
        break;
    case 3:
        SetCell(e, VARS(Vars_Set07, e)->cellId, cell);
        SetCell(e, 0x143, cell + 1);
        SetCell(e, 0x143, cell + 2);
        SetCell(e, 0x140, cell + 3);
        SetCell(e, 0x145, cell + 0x40);
        SetCell(e, 0x147, cell + 0x41);
        SetCell(e, 0x147, cell + 0x42);
        SetCell(e, 0x146, cell + 0x43);
        SetCell(e, 0x145, cell + 0x80);
        SetCell(e, 0x147, cell + 0x81);
        SetCell(e, 0x147, cell + 0x82);
        SetCell(e, 0x146, cell + 0x83);
        SetCell(e, 0x141, cell + 0xc0);
        SetCell(e, 0x144, cell + 0xc1);
        SetCell(e, 0x144, cell + 0xc2);
        SetCell(e, 0x142, cell + 0xc3);
        break;
    default:
        if (HandleTileHazard(e) != 0) {
            return;
        }
        RewCell(0x136, cell, e->layer);
        break;
    }
    PutObjWork(e);
}

// Writes the stand-in cell of a moving block at cell: 0x50 (0x79 on the upper layer), or the next number when it moves
// left or right.
void blockRewCell(u16 cell, Entity *e) {
    if ((e->layer >> 14) != 2) {
        if (e->direction & 8) {
            RewCell(0x51, cell, e->layer);
        } else {
            RewCell(0x50, cell, e->layer);
        }
    } else {
        if (e->direction & 8) {
            RewCell(0x7a, cell, e->layer);
        } else {
            RewCell(0x79, cell, e->layer);
        }
    }
}
