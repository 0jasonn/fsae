#include "engine/functions.h"
#include "global.h"
#include "actor/object/option.h"

// copy_appear, 0x0205c204: the copy panel slides in. First frame: picks the animation row for the panel phase and
// starts the move from the current x; later frames follow the move line and hand over to action 2 at the end.
void copy_appear(Entity *e) {
    Vars_Option *v = VARS(Vars_Option, e);
    effectState.panelShown = 1;
    if (e->subAction == 0) {
        u8 row;
        e->subAction++;
        e->subtimer = effectState.panelPhase;
        // the phase is read again after the subtimer store (volatile read keeps the second load)
        switch (*(volatile u8 *)&effectState.panelPhase) {
        case 0:
            row = 0;
            break;
        case 2:
            row = 1;
            break;
        case 3:
            row = 3;
            break;
        default:
            row = 2;
            break;
        }
        v->animBounds[1] = data_020d8ac8[row][e->type2 * 2];
        v->patBase = data_020d8ac8[row][e->type2 * 2 + 1];
        v->animBounds[0] = e->x.HALF.HI;
        ObjAnimMoveSet(e, v->animBounds, 0x14);
    } else if (ObjAnimMoveLine(e) != 0) {
        e->action = 2;
        e->subAction = 0;
    }
    miniPanelPatSet(e);
}
