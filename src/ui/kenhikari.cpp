#include "engine/functions.h"
#include "global.h"
#include "actor/object/kenhikari.h"

// kenhikari_init, 0x020688f4: opening logo light; the start delay comes from the table indexed by type2.
void kenhikari_init(Entity *e) {
    e->action++;
    *(u32 *)&e->spriteSettings |= 0x2000;
    e->spriteSettings.b0 = 2;
    e->spriteSettings.b14 = 1;
    e->spriteSettings.b30 = 0;
    e->x.HALF.HI = 0x9b;
    e->y.HALF.HI = 0x6c;
    e->subtimer = 0x32 - kenhikari_timerTable[e->type2];
    e->timer = e->subtimer;
    VARS(Vars_Kenhikari, e)->moveCounter = 0;
    VARS(Vars_Kenhikari, e)->angleA = 0;
    VARS(Vars_Kenhikari, e)->angleB = 0;
    VARS(Vars_Kenhikari, e)->unk_6a = 0;
    VARS(Vars_Kenhikari, e)->phase = 0;
    InitAnimationForceUpdate(e, e->type2 + 4);
}
