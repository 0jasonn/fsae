#include "engine/functions.h"
#include "actor/object/matsuri.h"
#include "global.h"

// Matsuri actor (module matsuri; matsuri = festival), set object 0x1d: once its switch flags are set, creates objects
// at random cells of a rectangle for a while, then sets a flag.

void matsuri_init(Entity *e);
void matsuri_wait(Entity *e);
void matsuri_ma(Entity *e);
void matsuri_ma2(Entity *e);
void matsuri_move(Entity *e);

// Handler of every action
static EntityFunc matsuri_actions[] = {matsuri_init, matsuri_wait, matsuri_ma, matsuri_ma2, matsuri_move};

// Runs the handler of the current action. (Provisional name.)
void matsuri(Entity *e) {
    matsuri_actions[e->action](e);
}

// Reads the rectangle (cell x, y, width, height) from the area info, stores the type bits and the duration (x seconds).
void matsuri_init(Entity *e) {
    u32 bits;

    VMATSURI(e)->typeBits = ParseTypeBits(e->type);
    e->action++;
    bits = (u32)GetInfoAdrs(e->areaIndex, e->timer);
    VMATSURI(e)->baseX = areaOrigins[e->areaIndex * 2] + ((bits & 0xff) << 4);
    bits = bits >> 8;
    VMATSURI(e)->baseY = areaOriginsY[e->areaIndex * 2] + ((bits & 0xff) << 4);
    bits = bits >> 8;
    VMATSURI(e)->rangeX = bits & 0xff;
    bits = bits >> 8;
    VMATSURI(e)->rangeY = bits & 0xff;
    if (e->y.HALF.HI == 0) {
        e->y.HALF.HI = 2;
    }
    VMATSURI(e)->spawnCount = e->x.HALF.HI * 0x3c;
}

// Waits until the area flags hold all type bits, then plays a sound and pauses 0x3c frames.
void matsuri_wait(Entity *e) {
    if ((VMATSURI(e)->typeBits & em12_typeMasks[e->areaIndex]) != VMATSURI(e)->typeBits) {
        return;
    }
    SoundReq(0x800d01a7);
    e->action++;
    e->timer = 0x3c;
}

// First pause (ma = interval), then starts a second one of 0x3c frames.
void matsuri_ma(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action++;
        e->timer = 0x3c;
    }
}

// Second pause.
void matsuri_ma2(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action++;
    }
}

// While the time runs, on one frame in 8 creates set object 0 of type y with smoke at a random cell; then sets flag bit
// type2 and removes itself.
void matsuri_move(Entity *e) {
    Entity *child;
    u16 count;
    u16 rangeX;
    u16 rangeY;
    u32 offsetX;
    u32 offsetY;

    count = VMATSURI(e)->spawnCount;
    VMATSURI(e)->spawnCount = count - 1;
    if (count != 0) {
        if (Random() & 7) {
            return;
        }
        if (objWorkCount >= 0x70) {
            return;
        }
        child = GetSetWork(0, (u8)e->y.HALF.HI, 1);
        if (child == NULL) {
            return;
        }
        rangeX = VMATSURI(e)->rangeX;
        rangeY = VMATSURI(e)->rangeY;
        offsetX = (Random() % (u32)rangeX) * 16 + 8;
        offsetY = (Random() % (u32)rangeY) * 16 + 8;
        child->x.HALF.HI = VMATSURI(e)->baseX + offsetX;
        child->y.HALF.HI = VMATSURI(e)->baseY + offsetY;
        child->areaIndex = e->areaIndex;
        child->timer = 3;
        child->layer = e->layer;
        KemuriSet(child);
        UpdateSpriteForCollisionLayer(child);
    } else {
        em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
        PutObjWork(e);
    }
}
