#include "engine/functions.h"
#include "global.h"
#include "actor/object/set66.h"
#include "actor/object/set67_init.h"

// Actor set67: a still object that shows the animation of its type.

void set67_animSingleFrame(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set67_anim0[] = {0, 0, 0, 0x80, 4, 0};
extern const u8 *const set67_anims[] = {set67_anim0, set67_anim0};

static const EntityFunc set67_actions[] = {set67_init, set67_animSingleFrame}; // indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void Set67(Entity *e) {
    set67_actions[e->action](e);
}

// set67_init(e) (0x020755c0): shows the object, starts action 1 and its animation. sortPriority is cleared twice (the original
// wrote it twice; one write gives different code).
void set67_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->action = 1;
    e->drawFlags.sortPriority = 0;
    e->drawFlags.sortPriority = 0;
    e->spriteSettings.drawList = 3;
    InitAnimationForceUpdate(e, e->type);
}

// Advances the animation by one frame. (Provisional name.)
void set67_animSingleFrame(Entity *e) {
    UpdateAnimationSingleFrame(e);
}
