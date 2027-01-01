#include "engine/functions.h"
#include "actor/object/block_neta.h"
#include "global.h"
#include "actor/object/idoyukaSp.h"

// Block (neta) actor (module block_neta): selects one of its three kinds by type: block_neta00 rewrites a random cell,
// space_key places a key at the start when the area's key part bit is set, idoyukaSp creates an object while the area
// flags hold all of its type bits.

void space_key(Entity *e);
void idoyukaSp(Entity *e);
void idoyukaSp_init(Entity *e);
void idoyukaSp_wait(Entity *e);
void idoyukaSp_wait2(Entity *e);

// Entries of 4 halfwords for InitObjFromEntry, indexed by e->timer
static u16 idoyukaSp_list[] = {
    0x0c16, 0x0308, 0x1118, 0x00d0, //
    0x0c16, 0x0309, 0x2108, 0x00d0, //
    0x0c16, 0x030a, 0x30f8, 0x00d0, //
    0x0c16, 0x030b, 0x40e8, 0x00d0, //
    0x0c16, 0x030c, 0x50d8, 0x00d0, //
    0x0c16, 0x040c, 0x5220, 0x42e8, //
    0x0c16, 0x0408, 0xa100, 0x4148,
};
static EntityFunc block_neta_typeActions[] = {block_neta00, space_key, idoyukaSp}; // indexed by e->type
// (x, y) of the 8 possible positions
static u16 block_neta_pairs[] = {104, 648, 104, 680, 136, 712, 168, 648, 200, 616, 232, 680, 264, 616, 264, 712};
static EntityFunc idoyukaSp_actions[] = {idoyukaSp_init, idoyukaSp_wait, idoyukaSp_wait2}; // handler of every action

// Runs the handler of the block's type (block_neta00, space_key, idoyukaSp). (Provisional name.)
void block_neta_typeDispatch(Entity *e) {
    block_neta_typeActions[e->type](e);
}

// block_neta00, 0x02059d90: picks one of 8 positions at random, rewrites the cell there (id 0x132) and creates the two
// follow-up objects (0x00 at the position, 0x19 lowered by 0xd0), then removes itself.
void block_neta00(Entity *e) {
    u32 xIndex;
    u32 yIndex;
    u8 r;
    Entity *child;

    r = Random() & 7;
    xIndex = r * 2;
    yIndex = xIndex + 1;
    RewCell(0x132, ((block_neta_pairs[xIndex] >> 4) | (((block_neta_pairs[yIndex] + 0xe0) >> 4) << 6)), e->layer);
    child = GetSetWork(0, 3, 0);
    if (child != NULL) {
        child->areaIndex = e->areaIndex;
        child->layer = e->layer;
        child->x.HALF.HI = block_neta_pairs[xIndex];
        child->y.HALF.HI = block_neta_pairs[yIndex];
    }
    child = GetSetWork(0x19, 0, 0);
    if (child != NULL) {
        child->areaIndex = e->areaIndex;
        child->layer = e->layer;
        child->x.HALF.HI = block_neta_pairs[xIndex];
        child->y.HALF.HI = block_neta_pairs[yIndex] + 0xd0;
    }
    PutObjWork(e);
}

// Creates a key item (set actor 0 type 5) here when the area's bit of keyPartFlags is set, then removes itself.
void space_key(Entity *e) {
    Entity *child;

    if ((gameState.keyPartFlags & (1 << (e->areaIndex - 1))) != 0) {
        child = GetSetWork(0, 5, 0);
        if (child != NULL) {
            child->areaIndex = e->areaIndex;
            child->layer = e->layer;
            child->x.HALF.HI = e->x.HALF.HI;
            child->y.HALF.HI = e->y.HALF.HI;
        }
    }
    PutObjWork(e);
}

// Runs the handler of the current action. (Provisional name.)
void idoyukaSp(Entity *e) {
    idoyukaSp_actions[e->action](e);
}

// Stores the type bits of type2 and goes on to the wait.
void idoyukaSp_init(Entity *e) {
    VIDOYUKA(e)->typeBits = ParseTypeBits(e->type2);
    e->action++;
}

// Waits until the area flags hold all type bits, then creates the object of entry timer of idoyukaSp_list.
void idoyukaSp_wait(Entity *e) {
    Entity *child;

    if ((VIDOYUKA(e)->typeBits & em12_typeMasks[e->areaIndex]) != VIDOYUKA(e)->typeBits) {
        return;
    }
    child = GetObjWork();
    if (child != NULL) {
        if (InitObjFromEntry(child, &idoyukaSp_list[e->timer * 4], e->areaIndex)) {
            child->areaIndex = e->areaIndex;
        }
    }
    e->action++;
}

// Waits until the flags no longer hold all type bits, then goes back to idoyukaSp_wait.
void idoyukaSp_wait2(Entity *e) {
    if (VIDOYUKA(e)->typeBits != (VIDOYUKA(e)->typeBits & em12_typeMasks[e->areaIndex])) {
        e->action--;
    }
}
