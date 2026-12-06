#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em0f_2.h"
#include "actor/enemy/em0e_units.h"


void darumaMgr(Entity *e) {
    s32 limit;
    Vars_Em0f *vars = VARS(Vars_Em0f, e);
    s32 z;
    Entity *tatsumaki;
    EntityFunc func;

    if ((vars->darumaMode & 0x80) == 0) {
        UpdateGravity(e, 0x1800);
        z = e->z.HALF.HI;
        limit = em0f_zLimitTable[vars->tatsumakiCount];
        if (limit <= z) {
            if (z != 0) {
                e->z.HALF.HI = limit;
                e->z.HALF.LO = 0;
                vars->darumaMode |= 0x80;
                vars->darumaTimer = 0xb4;
            } else {
                e->spriteSettings.b30 = 2;
                e->spriteSettings.b14 = 2;
                e->action = 0x10;
                e->poseId = 0x1a;
                vars->homingTimer = 0xf0;
                vars->darumaMode = 0;
                e->unk_5e.b0 = 2;
                InitAnimationForceUpdate(e, 2);
                e->spriteSettings.b30 = 1;
                e->spriteSettings.b14 = e->spriteSettings.b30;
            }
        }
    } else if (e->z.WORD == -0x400000) {
        vars->darumaTimer--;
        if (vars->darumaTimer == 0) {
            vars->darumaMode = 0;
            e->timer = 1;
            func = em0f_attackModeFuncs[vars->attackMode >> 4];
            func(e);
        }
    } else if (vars->darumaTimer != 0) {
        vars->darumaTimer--;
    } else {
        e->z.WORD -= 0x8000;
        if ((s16)e->z.HALF.LO == 0) {
            if (e->z.HALF.HI == -0x21 && vars->tatsumakiCount == 1) {
                tatsumaki = GetEnemyWork(0x29);
                if (tatsumaki != NULL) {
                    e->parent->type2 = 0;
                    tatsumaki->type = 1;
                    tatsumaki->type2 = 1;
                    ObjPosCopy(e, tatsumaki);
                    tatsumaki->parent = e;
                    tatsumaki->child = e->parent;
                    vars->tatsumakiCount++;
                    e->parent = tatsumaki;
                }
            } else if (e->z.HALF.HI == -0x31 && vars->tatsumakiCount == 2) {
                tatsumaki = GetEnemyWork(0x29);
                if (tatsumaki != NULL) {
                    e->parent->type2 = 0;
                                        tatsumaki->type2 = 1;
                    ObjPosCopy(e, tatsumaki);
                    tatsumaki->parent = e;
                    tatsumaki->child = e->parent;
                    vars->tatsumakiCount++;
                    e->parent = tatsumaki;
                }
            } else if (e->z.HALF.HI == -0x40) {
                vars->darumaTimer = 0x5a;
            }
        }
    }
    UpdateAnimationSingleFrame(e);
}
