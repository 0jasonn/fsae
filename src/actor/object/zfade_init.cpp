#include "engine/functions.h"
#include "global.h"
#include "actor/object/zfade.h"
#include "engine/display_state.h"
#include "game/keyclear_api.h"

// zfade_init, 0x0205b768: loads the fade parameters of the type from the table, opens the circle window and runs the
// first move step.
void zfade_init(Entity *e) {
    u16 *entry = &zeldaFadeTable[e->type * 10];
    Vars_Zfade *v = VARS(Vars_Zfade, e);
    v->phase = entry[2];
    v->vel = entry[3];
    v->accel = entry[4];
    v->accum = entry[5];
    v->vel2 = entry[6];
    v->accel2 = entry[7];
    v->duration = entry[2];
    InitCircleWindow((displayState.winIn & 0xff00) | entry[8], entry[9]);
    e->action++;
    zfade_move(e);
}
