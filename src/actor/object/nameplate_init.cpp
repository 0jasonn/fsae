#include "engine/functions.h"
#include "global.h"
#include "actor/object/nameplate.h"
#include "engine/effect_state.h"

// namePlate_init, 0x0205b9c0: shows the plate (pattern and slot from type2), marks the panel as shown and creates the
// object linked to it as its child.
void namePlate_init(Entity *e) {
    e->action = 1;
    e->unk_5e.b0 = e->type2;
    e->timer = 0;
    e->spriteSettings.b0 = 2;
    e->spriteSettings.b30 = 1;
    e->spriteSettings.b14 = 1;
    e->spriteSettings.b16 = 6;
    VARS(Vars_NamePlate, e)->hideMask = 0xff;
    e->unk_21 = e->type2;
    effectState.panelShown = 1;
    e->child = GetSetWork(0x3b, 3, e->type2);
    if (e->child != NULL) {
        e->child->parent = e;
    }
}
