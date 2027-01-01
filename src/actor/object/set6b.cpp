#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor set6b: a large picture that grows in, stays for a while and shrinks away.

extern s16 scrollArgs[3];

void set6b_init(Entity *e);
void set6b_wait(Entity *e);
void set6b_move(Entity *e);
void set6b_tidimu(Entity *e);

static EntityFunc set6b_actions[] = {set6b_init, set6b_wait, set6b_move, set6b_tidimu}; // indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void Set6b(Entity *e) {
    set6b_actions[e->action](e);
}

// Starts the picture at half size (affine scale 0x200); type 0 starts its special animation and sound.
void set6b_init(Entity *e) {
    u8 action;

    action = e->action;
    e->spriteSettings.draw = 1;
    e->spriteSettings.drawList = 0;
    e->action = action + 1;
    e->spriteSettings.oamPriority = 0;
    e->timer = 0xfc;
    AllocAffineSlot(e);
    scrollArgs[1] = 0x200;
    scrollArgs[0] = scrollArgs[1];
    scrollArgs[2] = 0;
    ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
    e->z.HALF.HI = 0x10;
    if (e->type == 0) {
        InitAnimationLoadGfx(e, 0, 3);
        SoundReq(0x19);
    } else {
        InitAnimationForceUpdate(e, 0);
    }
}

// set6b_wait, 0x02061330. Animates; when the timer runs out reloads it with 0xb4 and moves on, otherwise scales the
// sprite by 0x100 + timer, lifts it by timer / 16 and counts the timer down by 4.
void set6b_wait(Entity *e) {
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
        e->timer = 0xb4;
    }
}

// Animates; when the wait ends, hides the cockpit, plays a sound and goes on.
void set6b_move(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
    } else {
        e->action++;
        CockpitOff();
        SoundReq(0xad);
    }
    if (e->type == 0) {
        UpdateAnimationLoadGfx(e, 3);
    } else {
        UpdateAnimationSingleFrame(e);
    }
}

// Shrinks the picture again (tidimu: to shrink), then frees its affine slot and removes it.
void set6b_tidimu(Entity *e) {
    int next;

    if (e->type == 0) {
        UpdateAnimationLoadGfx(e, 3);
    } else {
        UpdateAnimationSingleFrame(e);
    }
    if (e->timer < 0xfc) {
        next = e->timer + 4;
        e->timer = (u8)next;
        scrollArgs[1] = (next & 0xff) + 0x100;
        scrollArgs[0] = scrollArgs[1];
        scrollArgs[2] = 0;
        ObjAffineSet2((const KnifeObjAffineSrcData *)scrollArgs, e);
        e->z.HALF.HI = e->timer >> 4;
    } else {
        FreeAffineSlot(e);
        PutObjWork(e);
    }
}
