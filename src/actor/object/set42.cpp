#include "engine/functions.h"
#include "global.h"
#include "actor/object/set42.h"
#include "actor/object/set42_actions.h"

// Set42 family (module set42), 0x0206c704 .. 0x0206c894. Address -> name: 0x0206c704 Set42, 0x0206c720 set42_init, 0x0206c7cc set42_wait,
// 0x0206c850 set42_move.

void Set42(Entity *e) {
    set42Table[e->action](e);
}

// Set42 actor (module set42). Address -> name:
//   0x0206c720 set42_init (original name)

extern s16 scrollArgs[3]; // scale x, scale y, angle for ObjAffineSet2

// Starts the actor: scaled up (0x200) and lifted, with the cg of the effect loaded; type 0 starts its special
// animation and sound, the others start animation 0.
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
        func_020859a0(e, 0, 3);
        SoundReq(0x19);
    } else {
        InitAnimationForceUpdate(e, 0);
    }
}

// set42_wait, 0x0206c7cc. Animates; when the timer runs out reloads it with 0x5a and moves on, otherwise scales the
// sprite by 0x100 + timer, lifts it by timer / 16 and counts the timer down by 4.
void set42_wait(Entity *e) {
    if (e->type == 0) {
        func_02085934(e, 3);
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

// Set42 family (module set42), from 0x0206c850.
// Address -> name: 0x0206c850 set42_move

void set42_move(Entity *e) {
    if (e->timer == 0) {
        gameState.clearState = 4;
    } else {
        e->timer--;
    }
    if (e->type == 0) {
        func_02085934(e, 3);
        return;
    }
    UpdateAnimationSingleFrame(e);
}
