// Displays a player's rank plate and reveals it when its delay expires.
#include "engine/functions.h"
#include "actor/object/setcommon.h"

void rank_plate(Entity *e) {
    u8 rank;

    if (e->action == 0) {
        e->action++;
        rank = (e->type2 >> 4) & 3;
        e->type2 &= 3;
        e->frameIndex = rank + 0x16;
        e->unk_16 = rank;
        e->x.HALF.HI = playerWork[e->type2].entity->x.HALF.HI;
        e->y.HALF.HI = playerWork[e->type2].entity->y.HALF.HI - mapState.scrollY + 0x14;
        e->timer = (rank + 1) * 0x1e;
    }

    if (e->timer == 0) {
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        e->spriteSettings.draw = 2;
        SoundReq(0x217);
    }
}
