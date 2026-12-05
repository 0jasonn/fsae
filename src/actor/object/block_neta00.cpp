#include "engine/functions.h"
#include "global.h"
#include "actor/object/block_neta.h"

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
