#include "engine/functions.h"
#include "global.h"
#include "actor/object/set42.h"
#include "actor/object/set42_actions.h"

// Actor set42: a large picture that comes in with a scaling effect and then sets gameState.clearState to 4.

void set42_wait(Entity *e);
void set42_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 set42_anim0[] = {0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0x80, 0x10, 0};

static EntityFunc set42_actions[] = {set42_init, set42_wait, set42_move}; // indexed by action
// Frame table of the picture (entry 3 of gfxFrameTables)
extern const u16 set42_gfxFrames[] = {64, 0, 64, 64, 64, 128, 64, 192};
extern const u8 *const set42_anims[] = {set42_anim0};

// Runs the handler of the current action.
void Set42(Entity *e) {
    set42_actions[e->action](e);
}

extern s16 scrollArgs[3]; // scale x, scale y, angle for ObjAffineSet2

// Starts the picture at half size (affine scale 0x200) and lifted, with the cg of the effect loaded; type 0 starts its
// special animation and sound, the others start animation 0.
void set42_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->action++;
    e->spriteSettings.drawList = 0;
    e->drawFlags.sortPriority = 0;
    e->spriteSettings.oamPriority = 0;
    e->timer = 0xfc;
    AllocAffineSlot(e);
    scrollArgs[1] = 0x200;
    scrollArgs[0] = scrollArgs[1];
    scrollArgs[2] = 0;
    ObjAffineSet2((KnifeObjAffineSrcData *)scrollArgs, e);
    e->z.HALF.HI = 0x10;
    CgLoad(0x1b);
    if (e->type == 0) {
        InitAnimationLoadGfx(e, 0, 3);
        SoundReq(0x19);
    } else {
        InitAnimationForceUpdate(e, 0);
    }
}

// set42_wait, 0x0206c7cc. Animates; when the timer runs out reloads it with 0x5a and moves on, otherwise scales the
// sprite by 0x100 + timer, lifts it by timer / 16 and counts the timer down by 4.
void set42_wait(Entity *e) {
    if (e->type == 0) {
        UpdateAnimationLoadGfx(e, 3);
    } else {
        UpdateAnimationSingleFrame(e);
    }
    if (e->timer != 0) {
        scrollArgs[1] = e->timer + 0x100;
        scrollArgs[0] = scrollArgs[1];
        scrollArgs[2] = 0;
        ObjAffineSet2((KnifeObjAffineSrcData *)scrollArgs, e);
        e->z.HALF.HI = e->timer >> 4;
        e->timer -= 4;
    } else {
        e->action++;
        e->timer = 0x5a;
    }
}

// Animates; counts the timer down and from then on sets gameState.clearState to 4.
void set42_move(Entity *e) {
    if (e->timer == 0) {
        gameState.clearState = 4;
    } else {
        e->timer--;
    }
    if (e->type == 0) {
        UpdateAnimationLoadGfx(e, 3);
        return;
    }
    UpdateAnimationSingleFrame(e);
}
