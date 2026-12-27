#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/irq.h"
#include "ui/oplogo_shadow.h"
#include "engine/blend_request.h"

// Opening logo objects: the type dispatch and the title, sub title, sword, shadow, panel and "you" handlers.

extern EntityFunc oplogoTypeHandlers[]; // handler per type
extern EntityFunc oplogoTitleActions[]; // state table indexed by e->action

typedef struct Vars_Oplogo {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 holdTimer; // frames to wait before the appear step
} Vars_Oplogo;

// Runs the handler of the logo object's type.
void oplogo_typeDispatch(Entity *e) {
    oplogoTypeHandlers[e->type](e);
}

// Runs the handler of the current action of the title logo.
void oplogo_title(Entity *e) {
    oplogoTitleActions[e->action](e);
}

// Sets up the title logo sprite in the middle of the screen, starts its animation and sets a 7 step timer.
void oplogo_title_init(Entity *e) {
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = (e->type == 0) ? 2 : 1;
    e->spriteSettings.oamPriority = 1;
    e->action = e->action + 1;
    SPRITE_WORD(e) |= 0x2000;
    e->timer = 7;
    e->x.HALF.HI = 0x80;
    e->y.HALF.HI = 0x60;
    InitAnimationForceUpdate(e, e->type);
}

// Counts the timer down every other frame, then goes on to the move action with a 50 frame wait.
void oplogo_title_appear(Entity *e) {
    Vars_Oplogo *v = VARS(Vars_Oplogo, e);

    if (frameState.frameCount & 1) {
        return;
    }
    if (e->timer != 0) {
        e->timer = e->timer - 1;
    } else {
        v->holdTimer = 0x32;
        e->action = e->action + 1;
    }
}

// While the demo is at sub step 3, sometimes spawns a sword-ball sprite (1 frame in 128) and, until subtimer is set, a
// "you" object after random waits of 70 to 325 frames.
void oplogo_title_move(Entity *e) {
    Vars_Oplogo *v = VARS(Vars_Oplogo, e);

    if (taskSubStep != 3) {
        return;
    }
    if ((Random() & 0x7f) == 0) {
        GetSetWork(0x28, 9, Random() & 3);
    }
    if (e->subtimer != 0) {
        return;
    }
    v->holdTimer = v->holdTimer - 1;
    if (v->holdTimer != 0) {
        return;
    }
    GetSetWork(0x28, 5, 0);
    v->holdTimer = (Random() & 0xff) + 0x46;
}

// Opening logo actors, sub title and sword. Address -> name:
//   0x02067ed0 oplogo_sub_title (original name, state table oplogoSubTitleActions indexed by e->action)
//   0x02067eec oplogo_sub_title_init (original name)
//   0x02067f48 oplogo_sub_title_appear (original name)
//   0x02067f74 oplogo_NoOp (empty state)
//   0x02067f78 oplogo_sword (original name, state table oplogoSwordActions indexed by e->action)
//   0x02067f94 oplogo_sword_init (original name)
//   0x02067ff0 oplogo_sword_move (original name)

extern EntityFunc oplogoSubTitleActions[]; // state table indexed by e->action
extern EntityFunc oplogoSwordActions[]; // state table indexed by e->action

// Runs the handler of the current action of the sub title.
void oplogo_sub_title(Entity *e) {
    oplogoSubTitleActions[e->action](e);
}

// Sets up the sub title at the right edge, moving left.
void oplogo_sub_title_init(Entity *e) {
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    SPRITE_WORD(e) |= 0x2000;
    e->action = e->action + 1;
    e->x.HALF.HI = 0x100;
    e->y.HALF.HI = 0x60;
    e->direction = 0x18;
    e->speed = 0x810;
    InitAnimationForceUpdate(e, e->type);
}

// Moves the sub title left until x 0x80.
void oplogo_sub_title_appear(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI < 0x80) {
        e->x.HALF.HI = 0x80;
        e->action = e->action + 1;
    }
}

// Empty action: the object stays as it is.
void oplogo_NoOp(Entity *e) {
}

// Runs the handler of the current action of the sword.
void oplogo_sword(Entity *e) {
    oplogoSwordActions[e->action](e);
}

// Sets up the sword below the right edge, flying up and to the left.
void oplogo_sword_init(Entity *e) {
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    e->action = e->action + 1;
    SPRITE_WORD(e) |= 0x2000;
    e->x.HALF.HI = 0x108;
    e->y.HALF.HI = 0x118;
    e->speed = 0xc00;
    e->direction = 0x1d;
    InitAnimationForceUpdate(e, e->type);
}

// Moves the sword until y 0x60, then spawns a "you" object, plays a sound and starts a 0x3a frame timer.
void oplogo_sword_move(Entity *e) {
    MoveDir(e);
    if (e->y.HALF.HI > 0x60) {
        return;
    }
    e->y.HALF.HI = 0x60;
    GetSetWork(0x28, 5, 1);
    e->timer = 0x3a;
    e->action = e->action + 1;
    SoundReq(0x223);
}

// Opening logo objects, 0x02068044 to 0x0206829c. Names for func_ symbols: scratch/agentA/renames.txt.
extern EntityFunc oplogo_shadowTable[];

// While the timer runs, spawns four lights at set times; then sets the sword drifting to the right.
void oplogo_sword_test0(Entity *e) {
    switch (e->timer) {
    case 0x3a:
        GetSetWork(0x28, 0xa, 0);
        break;
    case 0x35:
        GetSetWork(0x28, 0xa, 1);
        break;
    case 0x2e:
        GetSetWork(0x28, 0xa, 2);
        break;
    case 0x26:
        GetSetWork(0x28, 0xa, 3);
        break;
    }
    if (e->timer-- != 0) {
        return;
    }
    e->action++;
    e->direction = 8;
    e->speed = 0x200;
}

// Slows the drifting sword until it stops.
void oplogo_sword_test1(Entity *e) {
    MoveDir(e);
    e->speed -= 0x10;
    if (e->speed <= 0) {
        e->action++;
        e->timer = 0;
    }
}

// After the timer, sends the sword to the left and spawns its three shadows at its place and the sub title.
void oplogo_sword_wait(Entity *e) {
    Entity *sword;
    if (e->timer-- != 0) {
        return;
    }
    e->action++;
    e->direction = 0x18;
    e->speed = 0x800;
    sword = GetSetWork(0x28, 2, 0);
    sword->x.HALF.HI = e->x.HALF.HI;
    sword->y.HALF.HI = e->y.HALF.HI;
    sword = GetSetWork(0x28, 2, 1);
    sword->x.HALF.HI = e->x.HALF.HI;
    sword->y.HALF.HI = e->y.HALF.HI;
    sword = GetSetWork(0x28, 2, 2);
    sword->x.HALF.HI = e->x.HALF.HI;
    sword->y.HALF.HI = e->y.HALF.HI;
    GetSetWork(0x28, 3, 0);
    SoundReq(0x209);
}

// Moves the sword left until x 0x50, then waits 5 frames.
void oplogo_sword_left(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI >= 0x50) {
        return;
    }
    e->x.HALF.HI = 0x50;
    e->action++;
    e->timer = 5;
}

// After the wait: fades, spawns the title logo, removes the sword and goes on to the next demo sub step.
void oplogo_sword_end(Entity *e) {
    if (--e->timer != 0) {
        return;
    }
    FadeSet(2, 8);
    GetSetWork(0x28, 0, 0);
    PutObjWork(e);
    taskSubStep++;
    SoundReq(0x20a);
    SoundReq(0x1b2);
}

// Runs the handler of the current action of a sword shadow.
void oplogo_shadow(Entity *e) {
    oplogo_shadowTable[e->action](e);
}

// 0x020682ac (original name). Initialises the shadow of the opening logo letters.
void oplogo_shadow_init(Entity *e) {
    u8 type = e->type2;

    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = type + 1;
    e->spriteSettings.oamPriority = 1;
    e->speed = (6 - type * 2) << 8;
    e->direction = 0x18;
    e->action++;
    *(u32 *)&e->spriteSettings |= 0x2000;
    InitAnimationForceUpdate(e, (u8)(type + 0xc));
}

// Opening logo objects, continued from 0x02068314 (oplogo_2 unit; panel_nop is a no-op state).
extern EntityFunc oplogo_panelTable[];
extern EntityFunc oplogo_youTable[];

// Moves the shadow left up to its own x position (by type2) and removes it once a fade runs.
void oplogo_shadow_move(Entity *e) {
    s32 target;
    MoveDir(e);
    target = (e->type2 + 1) * 0x1a + 0x50;
    if (e->x.HALF.HI < target) {
        e->x.HALF.HI = target;
    }
    if (blendRequest.blendEnabled == 0) {
        return;
    }
    PutObjWork(e);
}

// Runs the handler of the current action of a panel.
void oplogo_panel(Entity *e) {
    oplogo_panelTable[e->action](e);
}

// Sets up a panel sprite near the top left corner, drifting up and to the left.
void panel_init(Entity *e) {
    u8 action = e->action;
    e->action = action + 1;
    *(u32 *)&e->spriteSettings |= 0x2000;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 0;
    e->direction = 0x1d;
    e->speed = 0x100;
    e->x.HALF.HI = 8;
    e->y.HALF.HI = 0x10;
    InitAnimationForceUpdate(e, (u8)(e->type2 + 4));
}

// Moves and animates the panel and removes it when the animation ends.
void panel_wait(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

// Empty action of the panel.
void panel_nop(Entity *e) {
}

// Runs the handler of the current action of a "you" object.
void oplogo_you(Entity *e) {
    oplogo_youTable[e->action](e);
}
