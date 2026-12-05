#include "engine/functions.h"
#include "global.h"
#include "actor/object/taimatsu.h"

typedef struct AreaOffset {
    u16 x;
    u16 y;
} AreaOffset;

// tp00_init, 0x02059694: packs the 12 torch positions (the area offset plus the table pair, in cells) into the actor's
// word list and links the child object created for the puzzle.
void tp00_init(Entity *e) {
    Entity *child;
    u8 i;
    for (i = 0; i < 12; i++) {
        s32 xSum = ((AreaOffset *)data_0213492c)[e->areaIndex].x + taimatsu_pairTable[i * 2];
        s32 ySum = ((AreaOffset *)data_0213492c)[e->areaIndex].y + taimatsu_pairTable[i * 2 + 1];
        VTP00(e)->packed[i] = (xSum >> 4) | ((ySum >> 4) << 6);
    }
    child = GetChildWork(e, 1, 0);
    if (child != NULL) {
        e->contactedEntity = child;
        child->contactedEntity = e;
    }
    e->action++;
}

// tp00_wait, 0x02059730: reads the area flag word. Both lit/state bits set (0x14) removes the object; with the 0x8 request
// bit it consumes one of the three flag bits (0x10, 0x20, 0x40) per request; once the two low bits are both set it
// clears 0x4, resets the puzzle and goes to the next action.
void tp00_wait(Entity *e) {
    u32 flags = em12_typeMasks[e->areaIndex];
    if ((flags & 0x14) == 0x14) {
        PutObjWork(e);
        return;
    }
    if (flags & 0x8) {
        if (!(flags & 0x10)) {
            em12_typeMasks[e->areaIndex] |= 0x10;
        } else if (!(flags & 0x20)) {
            em12_typeMasks[e->areaIndex] |= 0x20;
        } else if (!(flags & 0x40)) {
            em12_typeMasks[e->areaIndex] |= 0x40;
            PutObjWork(e);
            return;
        }
        em12_typeMasks[e->areaIndex] &= ~0x8;
    }
    if ((flags & 3) != 3) {
        return;
    }
    em12_typeMasks[e->areaIndex] &= ~0x4;
    taimatsu_clear(e);
    make_question(e);
    e->contactedEntity->action = 1;
    e->action++;
}
