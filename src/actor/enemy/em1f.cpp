#include "engine/functions.h"
#include "engine/entity.h"
#include "engine/data_0212c540.h"

// Actor em1f: slides when a player is in line or it is hit, faster and faster until it is blocked.

void em1f_init(Entity *e);
void em1f_wait(Entity *e);
void em1f_move(Entity *e);
void em1f_stop(Entity *e);

static const EntityFunc em1f_actions[] = {em1f_init, em1f_wait, em1f_move, em1f_stop};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em1f_anim0[] = {3, 255, 0, 0};
static const u8 em1f_anim1[] = {4, 5, 0, 0, 0, 4, 0, 1, 1, 4, 0, 0, 2, 4, 0, 0x80, 0xc, 0};
static const u8 em1f_anim2[] = {4, 5, 0, 0, 3, 255, 0, 0x80};

static const u8 em1f_hitbox[] = {0, 0, 8, 4, 4, 8, 4, 4};
extern const u8 *const em1f_anims[] = {em1f_anim0, em1f_anim1, em1f_anim2};

// Per-frame update of em1f: runs the handler of the current action.
void Em1f(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em1f_actions[e->action](e);
}

// Sets up picture and hitbox.
void em1f_init(Entity *e) {
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 5;
    e->hitbox = em1f_hitbox;
    InitAnimationForceUpdate(e, 0);
}

// Starts to slide towards a player in line, or away (the opposite of its last direction) on a contact of kind 1 to 3.
void em1f_wait(Entity *e) {
    u32 result = CheckPlayerInLine(e, 0xa);
    if (result & 0x80) {
        e->action = 2;
        e->speed = 0x40;
        e->direction = result & 0x18;
        InitAnimationForceUpdate(e, 1);
        return;
    }
    if (e->contactFlags < 1 || e->contactFlags > 3) {
        return;
    }
    e->action = 2;
    e->speed = 0x40;
    e->direction ^= 0x10;
    InitAnimationForceUpdate(e, 1);
}

// Slides, gaining speed, until it is blocked.
void em1f_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (ProcessMovement0(e) != 0) {
        if (e->speed < 0x110) {
            e->speed += 8;
        }
        return;
    }
    e->action = 3;
    InitAnimationForceUpdate(e, 2);
}

// Waits for the stopping animation to end, then waits again.
void em1f_stop(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        e->action = 1;
    }
}
