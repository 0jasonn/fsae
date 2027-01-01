#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor set2a: an animation that starts with a sound; type 1 removes itself after a short time.

void set2a_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set2a_anim[] = {0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0x80, 0x14, 0};
extern const u8 *const set2a_anims[] = {set2a_anim};

static const EntityFunc set2a_actions[] = {set2a_init, set2a_move}; // indexed by e->action

// Runs the handler of the current action.
void Set2a(Entity *e) {
    set2a_actions[e->action](e);
}

// Shows the animation and plays sound 0x2a; type 1 starts 8 pixels higher and lives for 0x28 frames.
void set2a_init(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    if (e->type == 1) {
        e->y.HALF.HI -= 8;
        e->timer = 0x28;
    }
    InitAnimationForceUpdate(e, 0);
    EnqueueSFX(0x2a);
}

// Animates; type 1 is removed when its timer runs out.
void set2a_move(Entity *e) {
    u8 timer;
    UpdateAnimationSingleFrame(e);
    if (e->type != 1) {
        return;
    }
    timer = e->timer;
    e->timer = timer - 1;
    if (timer != 0) {
        return;
    }
    PutObjWork(e);
}
