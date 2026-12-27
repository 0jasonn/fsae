#include "engine/functions.h"
#include "global.h"
#include "actor/object/zfade.h"
#include "engine/map_state.h"
#include "engine/blend_request.h"
#include "game/trianglewin.h"

// The window effect of the zelda fade (zfade): the per-frame update.

// Draws the window around the parent (or the screen centre), changes its size and angle by their speeds and ends when
// the size leaves 0 to 500. x and y are stored directly in both arms (no joined local for y), which the match needs.
void zfade_move(Entity *e) {
    Vars_Zfade *v = VARS(Vars_Zfade, e);
    if (e->parent == NULL) {
        e->x.HALF.HI = 0x80;
        e->y.HALF.HI = 0x60;
    } else {
        e->x.HALF.HI = e->parent->x.HALF.HI - mapState.scrollX;
        e->y.HALF.HI = e->parent->y.HALF.HI - mapState.scrollY;
    }
    if (v->phase < 0) {
        MakeTriangleWindow(e->x.HALF.HI, e->y.HALF.HI, 0, 0);
        zeldaFadeFlag = 1;
        PutObjWork(e);
        return;
    }
    if (v->phase > 500) {
        MakeTriangleWindow(e->x.HALF.HI, e->y.HALF.HI, 500, 0);
        zeldaFadeFlag = 1;
        PutObjWork(e);
        return;
    }
    v->phase += v->vel;
    v->vel += v->accel;
    if (v->vel > 0x10) {
        v->vel = 0x10;
    }
    if (v->vel < -0x10) {
        v->vel = -0x10;
    }
    if (v->vel < 0) {
        if (v->phase <= 0) {
            blendRequest.blendWeight = 0;
        } else {
            blendRequest.blendWeight = (v->phase << 8) / v->duration;
            blendRequest.blendStep = 0;
        }
    }
    s32 oldAccum = v->accum;
    s32 oldVel2 = v->vel2;
    v->vel2 += v->accel2;
    v->accum = oldAccum + oldVel2;
    if (v->vel2 > 0x10) {
        v->vel2 = 0x10;
    }
    if (v->vel2 < -0x10) {
        v->vel2 = -0x10;
    }
    MakeTriangleWindow(e->x.HALF.HI, e->y.HALF.HI, v->phase, v->accum);
}
