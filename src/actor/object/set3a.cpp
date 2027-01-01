#include "engine/functions.h"
#include "global.h"
#include "engine/blend_request.h"
#include "game/keyclear_api.h"
#include "engine/misc.h"
#include "actor/object/zfade.h"
#include "engine/display_state.h"
#include "engine/map_state.h"
#include "game/trianglewin.h"

// The zelda fade (zfade): a fade with a window effect and the flag that says it is done. Set object 0x3a is the window
// effect; it runs its state handlers until the flag is set.

// paletteA, paletteB, start, velocity, accel, accumInit, vel2Init, accel2Init, windowA, windowB of every fade type
static ZeldaFadeEntry zeldaFadeTable[] = {
    {1, 4, 280, 0xfffa, 0, 0, 0xfff8, 0, 0x1f, 0x3f},
    {2, 4, 0, 4, 0, 0, 6, 0, 0x1f, 0x3f},
    {3, 4, 0, 4, 0, 0, 0xfffa, 0, 0x3f, 0x1f},
};
static EntityFunc set3a_actions[] = {zfade_init, zfade_move}; // indexed by e->action

// Starts the fade of the given table entry around the actor: creates the window effect (set actor 0x3a), clears the
// done flag (sets it when no object is free) and fades the palettes.
void ZeldaFadeSet(Entity *e, u32 index) {
    Entity *child;
    const ZeldaFadeEntry *entry;

    entry = &zeldaFadeTable[index];
    child = GetSetWork(0x3a, index & 0xff, 0);
    if (child != NULL) {
        child->parent = e;
        zeldaFadeFlag = 0;
    } else {
        zeldaFadeFlag = 1;
    }
    blendRequest.fadeRunning = 0;
    FadeSet(entry->paletteA & 0xff, entry->paletteB & 0xff);
}

// Returns the done flag of the zelda fade.
u8 ZeldaFadeFlagGet(void) {
    return zeldaFadeFlag;
}

// Ends the zelda fade: stops the effect window and sets the done flag.
void ZeldaFadeFinish(void) {
    StopEffectWindow();
    zeldaFadeFlag = 1;
    blendRequest.fadeRunning = 1;
    blendRequest.blendEnabled = 0;
}

// Removes the actor when zeldaFadeFlag is 1, else runs the handler of the current action.
void Set3a(Entity *e) {
    if (zeldaFadeFlag == 1) {
        PutObjWork(e);
        return;
    }
    set3a_actions[e->action](e);
}

// zfade_init, 0x0205b768: loads the fade parameters of the type from the table, opens the circle window and runs the
// first move step.
void zfade_init(Entity *e) {
    ZeldaFadeEntry *entry = (ZeldaFadeEntry *)((u16 *)zeldaFadeTable + e->type * 10);
    Vars_Zfade *v = VARS(Vars_Zfade, e);
    v->phase = entry->start;
    v->vel = entry->velocity;
    v->accel = entry->accel;
    v->accum = entry->accumInit;
    v->vel2 = entry->vel2Init;
    v->accel2 = entry->accel2Init;
    v->duration = entry->start;
    InitCircleWindow((displayState.winIn & 0xff00) | entry->windowA, entry->windowB);
    e->action++;
    zfade_move(e);
}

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
