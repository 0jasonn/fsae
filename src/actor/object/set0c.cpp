#include "engine/functions.h"
#include "actor/object/set0c.h"
#include "global.h"
#include "actor/enemy/rewcell_back.h"

// Set0c actor (module set0c): appears when its cell bits are set and vanishes again.

void set0c_init(Entity *e);
void set0c_wait(Entity *e);
void set0c_appear(Entity *e);
void set0c_vanish(Entity *e);

static const u8 set0c_hitboxType2[] = {0, 0, 0, 0, 0, 0, 12, 12}; // used when type2 & 2
// Handler of every action
static const EntityFunc set0c_actions[] = {set0c_init, set0c_wait, set0c_appear, set0c_vanish};
static const u8 set0c_hitbox[] = {0, 0, 0, 0, 0, 0, 6, 6}; // used when type2 bit 1 is clear

// Set object 0x0c: runs the handler of the current action.
void Set0c(Entity *e) {
    set0c_actions[e->action](e);
}

// Remembers the type bits and the cell and picks the hitbox.
void set0c_init(Entity *e) {
    e->action++;
    VS0C(e)->typeBits = ParseTypeBits(e->type);
    s32 x = (e->x.HALF.HI - mapState.originX) >> 4;
    s32 y = (e->y.HALF.HI - mapState.originY) >> 4;
    VS0C(e)->cell = x | (y << 6);
    if (e->type2 & 2) {
        e->hitbox = set0c_hitboxType2;
    } else {
        e->hitbox = set0c_hitbox;
    }
}

// Waits until the area flags hold all type bits.
void set0c_wait(Entity *e) {
    if ((VS0C(e)->typeBits & em12_typeMasks[e->areaIndex]) == VS0C(e)->typeBits) {
        e->action++;
    }
}

// Lets it appear with sound and smoke: type2 0 and 1 write cell 0x107 and move players off it. Even type2 is then
// removed; the vanish delay is timer seconds.
void set0c_appear(Entity *e) {
    switch (e->type2) {
    case 0:
    case 1:
        RewCell(0x107, VS0C(e)->cell, e->layer);
        AshimotoCheck(e);
        break;
    }
    SoundReq(0x10);
    KemuriSet(e);
    if ((e->type2 & 1) == 0) {
        PutObjWork(e);
    }
    u8 action = e->action;
    e->action = action + 1;
    u8 timer = e->timer;
    VS0C(e)->vanishDelay = timer * 60;
}

// type2 1 only: once the flags are cleared and the delay is over, puts the old cell back with smoke and waits again.
// Removed when the cell is 0x108.
void set0c_vanish(Entity *e) {
    u32 mask;
    if (e->type2 != 1) {
        return;
    }
    if (GetCellKindAtEntity(e) == 0x108) {
        PutObjWork(e);
        return;
    }
    mask = em12_typeMasks[e->areaIndex];
    if ((VS0C(e)->typeBits & mask) == VS0C(e)->typeBits) {
        return;
    }
    if (VS0C(e)->vanishDelay != 0) {
        VS0C(e)->vanishDelay--;
        return;
    }
    e->action = 1;
    RewCellBack(VS0C(e)->cell, e->layer);
    KemuriSet(e);
}
