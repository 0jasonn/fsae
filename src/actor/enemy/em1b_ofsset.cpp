// N3 (round 15): not retried (colour tie child/mask); still 5 diff lines.
// ofsset 0x0202f554: 5 diff lines, child pointer r3/mask r2 instead of r2/r3. 240 expression forms of the last statement, local types, statement orders and declaration orders (dls) all stay at 5.
// ofsset 0x0202f554: 5 diff lines, child pointer in r3/mask in r2 instead of r2/r3 in the last statement (see agentC1 notes); local word/mask/anim/child temps and statement orders tried.
#include "engine/functions.h"
#include "engine/frame_counter.h"
#include "actor/enemy/em1b.h"

#pragma opt_common_subs off
void ofsset(Entity *e) {
    s32 dx;
    s32 dy;
    u8 slot;
    u8 shift;
    u32 mask;
    u32 anim;
    u32 word;

    if (e->child == NULL) {
        return;
    }
    dx = e->x.HALF.HI - VARS(Vars_Em1bType1, e)->savedX + 8;
    dy = e->y.HALF.HI - VARS(Vars_Em1bType1, e)->savedY + 8;
    slot = frameCounter.frame & 7;
    VARS(Vars_Em1bType1, e->child)->trail[slot] = (u8)((dx & 0xf) + (((u32)(dy << 28)) >> 24));
    shift = (frameCounter.frame & 7) << 2;
    mask = 0xf;
    mask = ~(mask << shift);
    anim = e->animationState & 7;
    word = VARS(Vars_Em1bType1, e->child)->frameAnims;
    VARS(Vars_Em1bType1, e->child)->frameAnims = (mask & word) | (anim << shift);
}

#pragma opt_common_subs reset
