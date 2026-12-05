#include "engine/functions.h"
#include "global.h"
#include "actor/object/set4c.h"

// set4c_init, 0x0205e3d4: sets the status, damage and hitbox of its type and loads the rest/active frame counts
// from the table indexed by the low nibble of type2 (the high nibble gives the first wait, in 0x3c frame steps).
void set4c_init(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);
    e->action = 1;
    e->statusFlags = 0x19;
    e->poseId = 0x17;
    e->unk_5c = 0x55;
    e->unk_40 = 0x24;
    e->attackKnockback = 6;
    e->attackDamage = 4;
    e->hitbox = data_020d8dc8[e->type];
    v->activeFrames = data_020d8dbc[(e->type2 & 0xf) * 2];
    v->timer = (e->type2 >> 4) * 0x3c;
    v->restFrames = data_020d8dbc[(e->type2 & 0xf) * 2 + 1];
    if (v->timer == 0) {
        v->timer = 1;
    }
    InitAnimationForceUpdate(e, e->type);
}
