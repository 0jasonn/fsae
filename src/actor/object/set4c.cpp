#include "engine/functions.h"
#include "global.h"
#include "actor/object/set4c.h"

// Actor set4c: a hazard that appears and hurts at regular intervals.

// Runs the handler of the current action.
void Set4c(Entity *e) {
    set4c_actions[e->action](e);
}

// set4c_init, 0x0205e3d4: sets the status, damage and hitbox of its type and loads the rest/active frame counts
// from the table indexed by the low nibble of type2 (the high nibble gives the first wait, in 0x3c frame steps).
void set4c_init(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);
    e->action = 1;
    e->statusFlags = 0x19;
    e->hitType = 0x17;
    e->collisionMask = 0x55;
    e->hurtType = 0x24;
    e->attackKnockback = 6;
    e->attackDamage = 4;
    e->hitbox = set4c_hitboxes[e->type];
    v->activeFrames = set4c_frameCounts[(e->type2 & 0xf) * 2];
    v->timer = (e->type2 >> 4) * 0x3c;
    v->restFrames = set4c_frameCounts[(e->type2 & 0xf) * 2 + 1];
    if (v->timer == 0) {
        v->timer = 1;
    }
    InitAnimationForceUpdate(e, e->type);
}

// Counts the wait down, then shows the actor and lets it hit for activeFrames.
void set4c_wait(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);

    v->timer--;
    if (v->timer != 0) {
        return;
    }
    v->timer = v->restFrames;
    v->activeCount = v->activeFrames;
    e->action = 2;
    e->spriteSettings.draw = 1;
    e->statusFlags |= 0x80;
}

// Animates, with a sound on marked frames. After activeFrames and the end of the animation it hides and waits again.
void set4c_move(Entity *e) {
    Vars_Set4c *v = VARS(Vars_Set4c, e);

    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        e->frame = 0;
        EnqueueSFX(0x7b);
    }
    if (v->activeCount != 0) {
        v->activeCount--;
        return;
    }
    if (!(e->frame & 0x80)) {
        return;
    }
    e->action = 1;
    e->spriteSettings.draw = 0;
    e->statusFlags &= 0x7f;
}
