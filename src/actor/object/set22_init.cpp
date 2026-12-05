#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set22.h"

// set22_init, 0x02065eb0: snaps the actor to the world position of its map cell (area origin plus the cell offset),
// keeps the in-cell position, loads the command stream and starts the first action.
void set22_init(Entity *e) {
    Vars_Set22 *v = VARS(Vars_Set22, e);
    int x = e->x.HALF.HI;
    v->cellX = (x & 0x3f) * 8 + 8;
    e->x.HALF.HI = data_0213492c[e->areaIndex * 2] + ((x & 0xfc0) >> 2) + v->cellX;
    int y = e->y.HALF.HI;
    v->cellY = (y & 0x3f) * 8 + 8;
    e->y.HALF.HI = em12_spawnOffsetY[e->areaIndex * 2] + ((y & 0xfc0) >> 2) + v->cellY;
    v->scriptPtr = (u16 *)GetInfoAdrs(e->areaIndex, e->type);
    v->typeBits = 0;
    e->action++;
    v->frameTimer = 1;
    func_0208ae30(e);
}
