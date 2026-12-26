#include "engine/functions.h"
#include "global.h"
#include "actor/object/zfade.h"
#include "engine/display_state.h"
#include "game/keyclear_api.h"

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
