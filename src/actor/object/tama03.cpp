#include "engine/functions.h"
#include "ui/stagesel_common.h"

// Actor tama03: a small actor whose two actions do nothing.

void tama03_nop(Entity *e);
void tama03_nop2(Entity *e);

static const EntityFunc tama03_actions[] = {tama03_nop, tama03_nop2}; // Indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 tama03_anim0[] = {4, 4, 0, 0, 5, 4, 0, 0, 6, 4, 0, 0, 7, 4, 0, 0x80, 0x10, 0};
static const u8 tama03_anim1[] = {4, 4, 0, 0, 7, 4, 0, 0, 6, 4, 0, 0, 5, 4, 0, 0x80, 0x10, 0};
static const u8 tama03_anim2[] = {0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0x80, 0x10, 0};
static const u8 tama03_anim3[] = {0, 4, 0, 0, 3, 4, 0, 0, 2, 4, 0, 0, 1, 4, 0, 0x80, 0x10, 0};
extern const u8 *const tama03_anims[] = {tama03_anim0, tama03_anim1, tama03_anim2, tama03_anim3};

// Tama03, 0x0207e5c0. Runs the action of the current state.
void Tama03(Entity *e) {
    tama03_actions[e->action](e);
}

// tama03_nop, 0x0207e5dc. Does nothing.
void tama03_nop(Entity *e) {
}

// tama03_nop2, 0x0207e5e0. Does nothing.
void tama03_nop2(Entity *e) {
}
