#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"

// Actor set3f: a still picture (animation = type) drawn on its layer.

void set3f_init(Entity *e);
void set3f_nop(Entity *e);

static const EntityFunc set3f_actions[] = {set3f_init, set3f_nop}; // indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set3f_anim0[] = {0, 255, 0, 0x80};
static const u8 set3f_anim1[] = {1, 255, 0, 0x80};
static const u8 set3f_anim2[] = {2, 255, 0, 0x80};
extern const u8 *const set3f_anims[] = {set3f_anim0, set3f_anim1, set3f_anim2};

// Runs the handler of the current action.
void Set3f(Entity *e) {
    set3f_actions[e->action](e);
}

// Shows animation number type on the layer of the actor.
void set3f_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, e->type);
}

// Empty: there is nothing to do after the init.
void set3f_nop(Entity *e) {
}
