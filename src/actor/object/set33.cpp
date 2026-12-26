#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/vgroup.h"
#include "actor/object/set33_actions.h"
#include "global.h"

extern EntityFunc set33Table[];        // set33Table, indexed by action

// Set33, 0x0206a0c8: runs the state function for the current action.
void Set33(Entity *e) {
    set33Table[e->action](e);
}

// Writes one cell of the block on the layer of the actor
static inline void setCell(Entity *e, u16 id, int pos) {
    RewCell(id, pos, e->layer);
}

// set33_init, 0x0206a0e4: sets up a block of (type + 2) x (type + 2) cells that can be lifted: moves the actor to the
// middle of the block, remembers where it lands and writes the solid cells of the block (other ids on layer 2).
void set33_init(Entity *e) {
    u16 cell;
    int index;
    int direction;

    e->spriteSettings.draw = 1;
    e->type2 = 0;
    e->drawFlags.sortPriority = 3;
    if (e->type == 0) {
        e->spriteSettings.shadowType = 2;
    } else {
        e->spriteSettings.shadowType = 3;
    }
    cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    e->x.HALF.HI += (s16)((e->type + 1) * 8);
    e->y.HALF.HI += (s16)((e->type + 1) * 8);
    direction = e->direction ^ 0x10;
    e->direction ^= 0x10;
    e->speed = set33_speeds[e->type];
    index = ((u8)direction >> 2) + e->type * 8;
    VARS(Vars_Set33, e)->savedX = e->x.HALF.HI + set33_landOffsets[(e->direction >> 2) + e->type * 8];
    VARS(Vars_Set33, e)->savedY = e->y.HALF.HI + set33_landOffsets[index + 1];
    e->action = 1;
    e->subtimer = 0x10;
    if (e->type != 0) {
        InitAnimationForceUpdate(e, 0);
    } else {
        InitAnimationForceUpdate(e, 1);
    }
    GetVGroup(e, set33_vgroups[e->type]);
    if ((e->layer >> 14) != 2) {
        switch (e->type) {
        case 0:
            setCell(e, 0x32, cell);
            setCell(e, 0x33, cell + 1);
            setCell(e, 0x34, cell + 64);
            setCell(e, 0x35, cell + 65);
            break;
        case 1:
            setCell(e, 0x36, cell);
            setCell(e, 0x37, cell + 1);
            setCell(e, 0x38, cell + 2);
            setCell(e, 0x39, cell + 64);
            setCell(e, 0x3a, cell + 65);
            setCell(e, 0x3b, cell + 66);
            setCell(e, 0x3c, cell + 128);
            setCell(e, 0x3d, cell + 129);
            setCell(e, 0x3e, cell + 130);
            break;
        case 2:
            setCell(e, 0x3f, cell);
            setCell(e, 0x40, cell + 1);
            setCell(e, 0x41, cell + 2);
            setCell(e, 0x42, cell + 3);
            setCell(e, 0x43, cell + 64);
            setCell(e, 0x44, cell + 65);
            setCell(e, 0x45, cell + 66);
            setCell(e, 0x46, cell + 67);
            setCell(e, 0x47, cell + 128);
            setCell(e, 0x48, cell + 129);
            setCell(e, 0x49, cell + 130);
            setCell(e, 0x4a, cell + 131);
            setCell(e, 0x4b, cell + 192);
            setCell(e, 0x4c, cell + 193);
            setCell(e, 0x4d, cell + 194);
            setCell(e, 0x4e, cell + 195);
            break;
        }
    } else {
        switch (e->type) {
        case 0:
            setCell(e, 0x5b, cell);
            setCell(e, 0x5c, cell + 1);
            setCell(e, 0x5d, cell + 64);
            setCell(e, 0x5e, cell + 65);
            break;
        case 1:
            setCell(e, 0x5f, cell);
            setCell(e, 0x60, cell + 1);
            setCell(e, 0x61, cell + 2);
            setCell(e, 0x62, cell + 64);
            setCell(e, 0x63, cell + 65);
            setCell(e, 0x64, cell + 66);
            setCell(e, 0x65, cell + 128);
            setCell(e, 0x66, cell + 129);
            setCell(e, 0x67, cell + 130);
            break;
        case 2:
            setCell(e, 0x68, cell);
            setCell(e, 0x69, cell + 1);
            setCell(e, 0x6a, cell + 2);
            setCell(e, 0x6b, cell + 3);
            setCell(e, 0x6c, cell + 64);
            setCell(e, 0x6d, cell + 65);
            setCell(e, 0x6e, cell + 66);
            setCell(e, 0x6f, cell + 67);
            setCell(e, 0x70, cell + 128);
            setCell(e, 0x71, cell + 129);
            setCell(e, 0x72, cell + 130);
            setCell(e, 0x73, cell + 131);
            setCell(e, 0x74, cell + 192);
            setCell(e, 0x75, cell + 193);
            setCell(e, 0x76, cell + 194);
            setCell(e, 0x77, cell + 195);
            break;
        }
    }
    EnqueueSFX(0xb);
}
