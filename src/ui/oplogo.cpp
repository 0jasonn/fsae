#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/irq.h"
#include "ui/oplogo_shadow.h"
#include "engine/blend_request.h"

// Opening logo objects: oplogo_typeDispatch, oplogo_title, oplogo_title_init, oplogo_title_appear, oplogo_title_move,
// oplogo_sub_title, oplogo_sub_title_init, oplogo_sub_title_appear, oplogo_NoOp, oplogo_sword, oplogo_sword_init,
// oplogo_sword_move, oplogo_sword_test0, oplogo_sword_test1, oplogo_sword_wait, oplogo_sword_left, oplogo_sword_end,
// oplogo_shadow, oplogo_shadow_init, oplogo_shadow_move, oplogo_panel, panel_init, panel_wait, panel_nop, oplogo_you.

// Opening logo actors, title. Address -> name:
//   0x02067d68 oplogo_typeDispatch (per-type handler table oplogoTypeHandlers indexed by e->type)
//   0x02067d84 oplogo_title (original name, state table oplogoTitleActions indexed by e->action)
//   0x02067da0 oplogo_title_init (original name)
//   0x02067e14 oplogo_title_appear (original name)
//   0x02067e50 oplogo_title_move (original name)

extern EntityFunc oplogoTypeHandlers[]; // handler per type
extern EntityFunc oplogoTitleActions[]; // state table indexed by e->action

typedef struct Vars_Oplogo {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 holdTimer; // frames to wait before the appear step
} Vars_Oplogo;

void oplogo_typeDispatch(Entity *e) {
    oplogoTypeHandlers[e->type](e);
}

void oplogo_title(Entity *e) {
    oplogoTitleActions[e->action](e);
}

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

void oplogo_sub_title(Entity *e) {
    oplogoSubTitleActions[e->action](e);
}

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

void oplogo_sub_title_appear(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI < 0x80) {
        e->x.HALF.HI = 0x80;
        e->action = e->action + 1;
    }
}

void oplogo_NoOp(Entity *e) {
}

void oplogo_sword(Entity *e) {
    oplogoSwordActions[e->action](e);
}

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

void oplogo_sword_test1(Entity *e) {
    MoveDir(e);
    e->speed -= 0x10;
    if (e->speed <= 0) {
        e->action++;
        e->timer = 0;
    }
}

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

void oplogo_sword_left(Entity *e) {
    MoveDir(e);
    if (e->x.HALF.HI >= 0x50) {
        return;
    }
    e->x.HALF.HI = 0x50;
    e->action++;
    e->timer = 5;
}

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

void oplogo_panel(Entity *e) {
    oplogo_panelTable[e->action](e);
}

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

void panel_wait(Entity *e) {
    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if (e->frame & 0x80) {
        PutObjWork(e);
    }
}

void panel_nop(Entity *e) {
}

void oplogo_you(Entity *e) {
    oplogo_youTable[e->action](e);
}
