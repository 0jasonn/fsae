#include "engine/functions.h"
#include "global.h"
#include "actor/object/kenhikari.h"
#include "engine/objaffine.h"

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

// kenhikari_move, 0x0206897c: moves the light along a circle (rotation by the sine table), then advances the three phase
// counters by a fraction of the start delay. After the first stage (phase 1) the light is removed when moveCounter
// reaches 0x4000.
void kenhikari_move(Entity *e) {
    Vars_Kenhikari *v;
    s32 xTerm;
    s32 yTerm;
    s32 scaleA;
    s32 s4;
    s32 s5;
    s32 s6;
    s64 t;
    u16 moveCounter;
    UpdateAnimationSingleFrame(e);
    v = VARS(Vars_Kenhikari, e);
    moveCounter = v->moveCounter;
    t = (s64)data_020c91fc[(moveCounter >> 4) * 2] * -0x42000 + 0x800;
    xTerm = (s32)(t >> 12);
    t = (s64)data_020c91fc[(moveCounter >> 4) * 2] * -0x5b000 + 0x800;
    yTerm = (s32)(t >> 12);
    switch (e->type2) {
    case 0:
        s6 = v->angleB;
        s4 = data_020ca7fc[0x64 / 2];
        s5 = data_020ca7fc[0x66 / 2];
        break;
    case 1:
        s6 = v->angleA;
        s4 = -data_020c91fc[(v->angleB >> 4) * 2];
        s5 = -data_020c91fc[(v->angleB >> 4) * 2 + 1];
        break;
    case 2:
        s6 = v->angleA;
        s4 = data_020cc7fc[0x64 / 2];
        s5 = data_020cc7fc[0x66 / 2];
        break;
    case 3:
        s6 = v->angleB;
        s4 = data_020ca7fc[0x64 / 2];
        s5 = data_020ca7fc[0x66 / 2];
        break;
    }
    scaleA = (s32)(((s64)data_020c91fc[(s6 >> 4) * 2] * 0x20000 + 0x800) >> 12);
    s4 = (s32)(((s64)s4 * scaleA + 0x800) >> 12);
    s5 = (s32)(((s64)s5 * scaleA + 0x800) >> 12);
    e->x.HALF.HI = ((xTerm + s4) >> 12) + 0x9b;
    e->y.HALF.HI = ((yTerm + s5) >> 12) + 0x6c;
    if (v->phase == 0) {
        v->moveCounter += (u16)_s32_div_f(0x1300, (u32)e->subtimer >> 1);
        if (v->moveCounter >= 0x1300) {
            v->phase++;
        }
    } else {
        v->moveCounter += (u16)_s32_div_f(0x2d00, (u32)e->subtimer >> 1);
        if (v->moveCounter >= 0x4000) {
            PutObjWork(e);
        }
    }
    v->angleA += (u16)_s32_div_f(0x8000, e->subtimer);
    if (v->angleA >= 0x8000) {
        v->angleA = 0x8000;
    }
    v->angleB += (u16)_s32_div_f(0x10000, e->subtimer);
    v->unk_6a += (u16)_s32_div_f(0x20000, e->subtimer);
    e->timer--;
    if (e->timer == 0) {
        v->angleB = 0;
        v->unk_6a = 0;
    }
}
