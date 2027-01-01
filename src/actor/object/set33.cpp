#include "engine/functions.h"
#include "engine/map_state.h"
#include "engine/vgroup.h"
#include "engine/player.h"
#include "actor/object/set33_actions.h"
#include "global.h"

// Actor set33, a block of 2x2 to 4x4 cells that can be lifted: it moves up, is thrown, flies and breaks apart and
// scatters items.

void set33_init(Entity *e);
void set33_liftup(Entity *e);
void set33_throw(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set33_anim0[] = {0, 255, 0, 0x80, 4, 0};
static const u8 set33_anim1[] = {1, 255, 0, 0x80, 4, 0};

// (x, y) in pixels of the items scattered when type 2 breaks
static const s8 set33_breakOffsets2[] = {-24, -24, -24, 24, -8, 0, 8, 0, 24, -24, 24, 24};
static const u8 set33_fxOffsetYByType[] = {8, 12, 16, 0}; // groundFxOffsetY per type
extern const u8 *const set33_anims[] = {set33_anim0, set33_anim1};

// Items to scatter, one picked at random per spot
static const u16 set33_breakItemTypes[] = {
    1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 6, 6, 6, 6, 6, 8, 8, 9, 10, 11, 12, 7, 7, 7, 7, 13, 13,
};
// The same for type 1
static const s8 set33_breakOffsets1[] = {-16, -16, -16, 16, 0, 0, 16, -16, 16, 16};
// Offset (x, y) of the landing point per type (8 values) and direction
static const s16 set33_landOffsets[] = {
    0, -16, 16, 0, 0, 16, -16, 0, 0, -24, 24, 0, 0, 24, -24, 0, 0, -32, 32, 0, 0, 32, -32, 0,
};
// Indexed by action
static const EntityFunc set33Table[] = {set33_init, set33_liftup, set33_lift, set33_throw, PutObjWork};
static const u16 set33_throwSpeeds[] = {320, 288, 256}; // initial speed per type when thrown
static const u16 set33_vgroups[] = {45, 46, 47}; // vgroup per type
static const u16 set33_speeds[] = {224, 320, 384}; // speed per type while it moves in
// (x, y) in pixels of the items scattered when type 0 breaks
static const s8 set33_breakOffsets0[] = {-8, -8, -8, 8, 8, -8, 8, 8};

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

// set33_liftup, 0x0206a7b8: moves up for subtimer frames, then jumps to the saved landing point and spawns a set-15
// object (type + 8) there.
void set33_liftup(Entity *e) {
    Vars_Set33 *v = VARS(Vars_Set33, e);
    Entity *found;
    u8 subtimer;
    s32 z;
    MoveDir(e);
    e->z.WORD -= 0x8000;
    e->subtimer--;
    if (e->subtimer != 0) { return; }
    e->action = 2;
    e->x.HALF.HI = v->savedX;
    e->y.HALF.HI = v->savedY;
    e->z.HALF.HI = 2 - 0x12;
    found = GetSetWork(0xf, (u8)(e->type + 8), 0);
    if (found == 0) {
        return;
    }
    ObjPosCopy(e, found);
}

// Throws the lifted platform: flags the riders selected by the timer bits and launches the actor upwards.
void set33_lift(Entity *e) {
    if (e->type2 == 0) {
        return;
    }
    if (e->timer & 1) {
        playerWork[0].stateParam = 1;
    }
    if (e->timer & 2) {
        playerWork[1].stateParam = 1;
    }
    if (e->timer & 4) {
        playerWork[2].stateParam = 1;
    }
    if (e->timer & 8) {
        playerWork[3].stateParam = 1;
    }
    e->action = 3;
    e->speed = set33_throwSpeeds[e->type];
    e->direction ^= 0x10;
    e->zVelocity = 0xc000;
    e->groundFxOffsetY = set33_fxOffsetYByType[e->type];
    EnqueueSFX(0xc);
}

// set33_throw, 0x0206a8e4: moves and falls; on landing hides the actor, breaks it apart and shakes the screen.
void set33_throw(Entity *e) {
    u8 nextAction;
    ProcessMovement2(e);
    UpdateCollisionLayer(e);
    if (!(e->layer & 0x8000)) {
        e->spriteSettings.oamPriority = 1;
        e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    }
    if (UpdateGravity(e, 0x1000)) {
        return;
    }
    nextAction = 4;
    e->action = nextAction;
    e->spriteSettings.draw = 0;
    breakset(e);
    YureSet(0x1e, e->type);
}

// Spawns the break effects and sound for the size (type 0 to 2), then scatters 4 to 6 objects picked at random from
// set33_breakItemTypes around it.
void breakset(Entity *e) {
    Entity *spawn;
    const s8 *offsets;
    s16 count;
    u8 zero = 0;
    switch (e->type) {
    case 0:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopy(e, spawn);
        }
        count = 3;
        offsets = set33_breakOffsets0;
        SoundReqClipped(e, 0x6b);
        break;
    case 1:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, zero, 0x80000);
        }
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, zero, zero - 0x80000);
        }
        count = 4;
        offsets = set33_breakOffsets1;
        SoundReqClipped(e, 0x6c);
        break;
    case 2:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, -0x100000, -0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, -0x100000, 0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0x100000, -0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0x100000, 0x100000);
        }
        count = 5;
        offsets = set33_breakOffsets2;
        SoundReqClipped(e, 0x6d);
        break;
    }
    for (; count >= 0; count--) {
        spawn = GetSetWork(zero, (u8)set33_breakItemTypes[Random() & 0x1f], 1);
        if (spawn != NULL) {
            spawn->direction = (Random() & 0x1f) | 0x80;
            ObjPosCopyOfs32(e, spawn, offsets[count * 2] << 16, offsets[count * 2 + 1] << 16);
        }
    }
}
