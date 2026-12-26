#include "engine/functions.h"
#include "global.h"
#include "engine/display_state.h"
#include "engine/irq.h"
#include "actor/object/ss.h"

extern const s8 effect_tenku_scrollSteps[]; // (dx, dy) scroll step pairs, 0x18 steps

// effect_tenku, 0x0206de60: after a 0xc frame delay scrolls the sky layer (BG1) by the step table every frame and
// moves to the next step every 16th frame; it removes itself when its type2 no longer matches the cursor index.
void effect_tenku(Entity *e) {
    if (e->subtimer < 0xc) {
        e->subtimer++;
        return;
    }
    if (e->action == 0) {
        e->action = 1;
        e->timer = 0;
    }
    displayState.bg[1].scrollX += effect_tenku_scrollSteps[e->timer * 2];
    displayState.bg[1].scrollY += effect_tenku_scrollSteps[e->timer * 2 + 1];
    if ((frameState.frameCount & 0xf) == 0) {
        e->timer = e->timer == 0x17 ? 0 : e->timer + 1;
    }
    if (e->type2 != KNIFE_CURSOR_INDEX()) {
        PutObjWork(e);
    }
}
