#include "engine/functions.h"
#include "global.h"

// Actor set4a: a moving effect that blinks between two palettes and disappears at a wall.

void set4a_init(Entity *e);
void set4a_move(Entity *e);

static const EntityFunc set4a_actions[] = {set4a_init, set4a_move}; // indexed by e->action
// (dx, dy) of the cell ahead, indexed by e->animationState
static const s8 set4a_probeOffsets[] = {0, -8, 8, 0, 0, 8, -8, 0};

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set4a_anim0[] = {0, 8, 1, 0, 1, 8, 1, 0, 2, 8, 1, 0, 3, 8, 1, 0x80, 0x10, 0};
static const u8 set4a_anim1[] = {4, 8, 1, 0, 5, 8, 1, 0, 6, 8, 1, 0, 7, 8, 1, 0x80, 0x10, 0};
static const u8 set4a_anim2[] = {0, 8, 0, 0, 1, 8, 0, 0, 2, 8, 0, 0, 3, 8, 0, 0x80, 0x10, 0};
static const u8 set4a_anim3[] = {4, 8, 0, 0, 5, 8, 0, 0, 6, 8, 0, 0, 7, 8, 0, 0x80, 0x10, 0};
extern const u8 *const set4a_anims[] = {set4a_anim0, set4a_anim1, set4a_anim2, set4a_anim3};

// Runs the handler of the current action.
void Set4a(Entity *e) {
    set4a_actions[e->action](e);
}

// Sets the state to 1, derives the facing frame from the direction and starts the animation.
void set4a_init(Entity *e) {
    e->action = 1;
    e->animationState = e->direction >> 2;
    InitAnimationForceUpdate(e, e->animationState >> 1);
    e->drawFlags.sortPriority = 3;
    e->spriteSettings.draw = 1;
    SoundReqClipped(e, 0x89);
}

#include "engine/frame_counter.h"

// Removes itself when the cell ahead is solid (collision 1 to 0x1f), else moves, animates and blinks.
void set4a_move(Entity *e) {
    s32 hitResult;

    hitResult = GetCollisionDataRelativeToEntity(e, set4a_probeOffsets[e->animationState],
                                                 set4a_probeOffsets[e->animationState + 1]);
    if (hitResult != 0 && (u32)hitResult < 0x20) {
        PutObjWork(e);
        return;
    }
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if (frameCounter.frame & 2) {
        e->spriteSettings.palette = 6;
    } else {
        e->spriteSettings.palette = 3;
    }
}
