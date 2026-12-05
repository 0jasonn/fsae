#include "engine/functions.h"
#include "actor/object/tama02.h"
#include "engine/sound/sound_api.h"

extern const s16 trigTable[];
extern const u16 data_020dcba4[];

void tama02_move(Entity *e) {
    if (VARS(Vars_Tama02, e)->partner->objKind == 1) {
        if (func_020860dc(VARS(Vars_Tama02, e)->partner) == 0) {
            e->health = 0;
            return;
        }
        data_0212ceca[VARS(Vars_Tama02, e)->partner->type * 0x94] = 1;
    }
    if (e->child->health == 0) {
        tobashiInit(e);
        return;
    }
    e->direction = e->direction - 8;
    if ((VARS(Vars_Tama02Parent, e->parent)->flags & 1) || VARS(Vars_Tama02, e)->partner->objKind != 1) {
        e->z.WORD -= 0x8000;
        e->x.WORD = e->child->x.WORD + (trigTable[e->direction] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2)];
        e->y.WORD = e->child->y.WORD - (trigTable[e->direction + 0x40] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2) + 1] - 6;
        if (VARS(Vars_Tama02Parent, e->parent)->flags & 1) {
            if (e->z.HALF.HI < -0x58) {
                tobashiInit(e);
            }
        } else if (data_020dcb94[VARS(Vars_Tama02Parent, e->parent)->parentKind] > e->z.HALF.HI) {
            tobashiInit(e);
        }
        if (VARS(Vars_Tama02, e)->partner->objKind != 1) {
            return;
        }
        VARS(Vars_Tama02, e)->partner->timer = 0xff;
        VARS(Vars_Tama02, e)->resetTimer--;
        if (VARS(Vars_Tama02, e)->resetTimer == 0) {
            VARS(Vars_Tama02, e)->resetTimer = (Random() & 0xf) + 0x18;
            DropRupeeDir(VARS(Vars_Tama02, e)->partner->type, data_02117ba0[Random() & 7], ((e->direction + 4) >> 3) & 0x1f);
        }
    } else {
        VARS(Vars_Tama02, e)->partner->timer = 0xff;
        if (--e->timer == 0) {
            e->timer = 0x3c;
            AddHeart(VARS(Vars_Tama02, e)->partner, -2);
            VARS(Vars_Tama02, e)->partner->iframes = 0x1e;
            PlSoundReq(VARS(Vars_Tama02, e)->partner, 0xc3);
        }
        if (playerKeys[VARS(Vars_Tama02, e)->partner->type] != 0) {
            if (VARS(Vars_Tama02, e)->swingTimer < 8) {
                VARS(Vars_Tama02, e)->swingTimer = 0;
            } else {
                VARS(Vars_Tama02, e)->swingTimer -= 8;
            }
        } else {
            VARS(Vars_Tama02, e)->swingTimer--;
        }
        if (VARS(Vars_Tama02, e)->swingTimer == 0) {
            tobashiInit(e);
            return;
        }
        if (VARS(Vars_Tama02, e)->partner->z.HALF.HI < -8) {
            tobashiInit(e);
            return;
        }
        e->x.WORD = e->child->x.WORD + (trigTable[e->direction] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2)];
        e->y.WORD = e->child->y.WORD - (trigTable[e->direction + 0x40] << 8) * data_020dcba4[(((-e->z.HALF.HI) >> 2) * 2) + 1] - 6;
    }
}
