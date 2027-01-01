#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/irq.h"
#include "ui/oplogo_shadow.h"
#include "engine/blend_request.h"
#include "actor/object/you.h"
#include "engine/local_player_index.h"
#include "engine/effect_state.h"
#include "engine/display_state.h"
#include "actor/object/object_handlers.h"
#include "actor/object/kenhikari.h"
#include "engine/objaffine.h"

// Actor set28, the opening logo objects: the type dispatch and the title, sub title, sword, shadow, panel, "you",
// button, press prompt, information layer, sword-ball and sword light handlers.

typedef struct Vars_Oplogo {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 holdTimer; // frames to wait before the appear step
} Vars_Oplogo;

void oplogo_title(Entity *e);
void oplogo_sword(Entity *e);
void oplogo_shadow(Entity *e);
void oplogo_sub_title(Entity *e);
void oplogo_panel(Entity *e);
void oplogo_you(Entity *e);
void oplogo_button(Entity *e);
void oplogo_fadeOff(Entity *e);
void oplogo_info(Entity *e);
void oplogo_kenhikari(Entity *e);
void oplogo_pwait(Entity *e);
void oplogo_title_init(Entity *e);
void oplogo_title_appear(Entity *e);
void oplogo_title_move(Entity *e);
void button_init(Entity *e);
void button_move(Entity *e);
void oplogo_sub_title_init(Entity *e);
void oplogo_sub_title_appear(Entity *e);
void oplogo_NoOp(Entity *e);
void oplogo_sword_init(Entity *e);
void oplogo_sword_move(Entity *e);
void oplogo_sword_test0(Entity *e);
void oplogo_sword_test1(Entity *e);
void oplogo_sword_wait(Entity *e);
void oplogo_sword_left(Entity *e);
void oplogo_sword_end(Entity *e);
void oplogo_shadow_move(Entity *e);
void you_move(Entity *e);
void oplogo_you_flash(Entity *e);
void panel_init(Entity *e);
void panel_wait(Entity *e);
void panel_nop(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set28_anim3[] = {
    11, 3, 0, 0, 10, 3, 0, 0, 9, 3, 0, 0, 8, 2, 0, 0, 7, 2, 0, 0, 6, 6, 0, 0,
    7, 3, 0, 0, 8, 3, 0, 0, 9, 11, 0, 0, 8, 2, 0, 0, 7, 2, 0, 0, 6, 2, 0, 0,
    5, 2, 0, 0, 4, 2, 0, 0, 5, 2, 0, 0, 6, 2, 0, 0, 7, 2, 0, 0, 8, 2, 0, 0,
    9, 2, 0, 0, 10, 2, 0, 0, 11, 255, 0, 0x80,
};
static const u8 set28_anim0[] = {0, 12, 0, 0, 1, 12, 0, 0x80, 8, 0};
static const u8 set28_anim1[] = {0, 255, 0, 0};
static const u8 set28_anim2[] = {2, 255, 0, 0};
static const u8 set28_anim4[] = {1, 255, 0, 0};
static const u8 set28_anim16[] = {
    0, 3, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 4, 5, 0, 0, 5, 5, 0, 0,
    6, 4, 0, 0, 7, 4, 0, 0, 8, 3, 0, 0, 8, 1, 0, 0x80,
};
static const u8 set28_anim5[] = {12, 255, 0, 0};
static const u8 set28_anim6[] = {13, 255, 0, 0};
static const u8 set28_anim7[] = {14, 255, 0, 0};
static const u8 set28_anim8[] = {15, 255, 0, 0};
static const u8 set28_anim9[] = {16, 255, 0, 0};
static const u8 set28_anim10[] = {17, 255, 0, 0};
static const u8 set28_anim11[] = {18, 255, 0, 0};
static const u8 set28_anim12[] = {19, 255, 0, 0};
static const u8 set28_anim13[] = {3, 255, 0, 0};
static const u8 set28_anim14[] = {3, 255, 0, 0};
static const u8 set28_anim15[] = {3, 255, 0, 0};

static EntityFunc oplogo_kenhikariTable[] = {kenhikari_init, kenhikari_move}; // indexed by action
extern const u8 *const set28_anims2[] = {
    set28_anim1, set28_anim2, set28_anim3, set28_anim4, set28_anim5, set28_anim6, set28_anim7, set28_anim8,
    set28_anim9, set28_anim10, set28_anim11, set28_anim12, set28_anim13, set28_anim14, set28_anim15,
};

extern const u8 *const set28_anims1[] = {set28_anim16};

// Handler per type
static EntityFunc oplogoTypeHandlers[] = {
    oplogo_title, oplogo_sword, oplogo_shadow, oplogo_sub_title, oplogo_panel, oplogo_you, oplogo_button,
    oplogo_fadeOff, oplogo_info, oplogo_kentama, oplogo_kenhikari, oplogo_pwait,
};
// Indexed by action
static EntityFunc oplogoTitleActions[] = {oplogo_title_init, oplogo_title_appear, oplogo_title_move};
static EntityFunc oplogo_buttonTable[] = {button_init, button_move}; // indexed by action
extern const u8 *const set28_anims0[] = {set28_anim0};

// Indexed by action
static EntityFunc oplogoSubTitleActions[] = {oplogo_sub_title_init, oplogo_sub_title_appear, oplogo_NoOp};
// Indexed by action
static EntityFunc oplogoSwordActions[] = {
    oplogo_sword_init, oplogo_sword_move, oplogo_sword_test0, oplogo_sword_test1, oplogo_sword_wait,
    oplogo_sword_left, oplogo_sword_end,
};
static EntityFunc oplogo_shadowTable[] = {oplogo_shadow_init, oplogo_shadow_move}; // indexed by action
static const u8 oplogo_youPosTable[] = {98, 108, 155, 108}; // (x, y) start position per type2
static EntityFunc oplogo_youTable[] = {you_init, you_move, oplogo_you_flash}; // indexed by action
static const u8 kenhikari_timerTable[] = {0, 5, 12, 20}; // start delay per type2
static EntityFunc oplogo_panelTable[] = {panel_init, panel_wait, panel_nop}; // indexed by action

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

// Sets up a sword shadow: draw list, speed and animation by type2, moving left.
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

// you_init, 0x02068428: opening logo "you" object; starts at its table position (type2 indexes it).
void you_init(Entity *e) {
    e->action++;
    *(u32 *)&e->spriteSettings |= 0x2000;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 0;
    e->x.HALF.HI = oplogo_youPosTable[e->type2 * 2];
    e->y.HALF.HI = oplogo_youPosTable[e->type2 * 2 + 1];
    e->timer = e->subtimer = 0;
    VARS(Vars_You, e)->moveCounter = 0;
    InitAnimationForceUpdate(e, 2);
}

// Moves the object along an arc about its table position, slowly then fast, then starts its flash action; subtimer
// times two screen fades.
void you_move(Entity *e) {
    u16 counter;
    s32 sine;
    u8 type;
    UpdateAnimationSingleFrame(e);
    counter = VARS(Vars_You, e)->moveCounter;
    sine = sinCosTable[(counter >> 4) * 2];
    type = e->type2;
    e->x.HALF.HI = oplogo_youPosTable[type * 2] + ((s32)(((s64)sine * (-1 << 18) + 0x800) >> 12) >> 12);
    e->y.HALF.HI = oplogo_youPosTable[type * 2 + 1] + ((s32)(((s64)sine * -0x5a000 + 0x800) >> 12) >> 12);
    switch (e->timer) {
    case 0:
        VARS(Vars_You, e)->moveCounter = counter + 0x33;
        if (VARS(Vars_You, e)->moveCounter >= 0x500) {
            e->timer = e->timer + 1;
        }
        break;
    case 1:
        VARS(Vars_You, e)->moveCounter = counter + 0x25c;
        if (VARS(Vars_You, e)->moveCounter >= 0x4000) {
            VARS(Vars_You, e)->moveCounter = 0x4000;
            e->action++;
            e->timer = 0xa;
        }
        break;
    }
    switch (e->subtimer) {
    case 0x1e:
        blendRequest.resetValue = -27;
        blendRequest.blendColor = 0;
        FadeSet(3, 0xc);
        break;
    case 0x28:
        blendRequest.resetValue = -27;
        blendRequest.blendColor = 0;
        FadeSet(5, 0xc);
        break;
    }
    e->subtimer++;
}

// Animates the object for timer frames, then removes it.
void oplogo_you_flash(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (--e->timer != 0) {
        return;
    }
    PutObjWork(e);
}

// Runs the handler of the current action of the button sprite.
void oplogo_button(Entity *e) {
    oplogo_buttonTable[e->action](e);
}

// Sets up the button sprite near the bottom of the screen.
void button_init(Entity *e) {
    u8 action = e->action;
    e->action = action + 1;
    e->x.HALF.HI = 0x100;
    e->y.HALF.HI = 0xc0;
    e->spriteIndex = 0x6b;
    e->tileLo = 0x80;
    *(u32 *)&e->spriteSettings |= 0x2000;
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 0;
    e->spriteSettings.tileHi = 2;
    e->spriteSettings.palette = 7;
    InitAnimationForceUpdate(e, 0);
}

// Shows the button sprite only to player 0, at demo sub step 4 while bit 7 of effectState.progress is set.
void button_move(Entity *e) {
    u8 value;
    if (localPlayerIndex == 0) {
        if ((effectState.progress & 0x80) && taskSubStep == 4) {
            value = 2;
        } else {
            value = 0;
        }
        e->spriteSettings.draw = value;
        UpdateAnimationSingleFrame(e);
    } else {
        e->spriteSettings.draw = 0;
    }
}

// oplogo_pwait (0x02068714): "press button" prompt of the opening logo. The first call places the sprite; afterwards it
// shows the prompt (b0 = 2) while the button blink bit is set.
void oplogo_pwait(Entity *e) {
    if (0 == e->action) {
        e->action = 1;
        e->x.HALF.HI = 0x100;
        e->y.HALF.HI = 0xc0;
        e->spriteIndex = 0x4e;
        e->tileLo = 0xa0;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.oamPriority = 0;
        e->spriteSettings.tileHi = 2;
        e->spriteSettings.palette = 7;
    } else {
        e->spriteSettings.draw = 0;
        if (taskSubStep != 4) {
            return;
        }
        if (localPlayerIndex == 0 && (effectState.progress & 0x80)) {
            return;
        }
        if (frameState.frameCount & 0x10) {
            e->spriteSettings.draw = 2;
        }
    }
}

// Keeps the object hidden.
void oplogo_fadeOff(Entity *e) {
    e->spriteSettings.draw = 0;
}

// Scrolls BG 0 in steps of 8 pixels: up to -0x90 at demo sub step 4, otherwise back to -0xc0.
void oplogo_info(Entity *e) {
    s16 offset = displayState.bg[0].scrollY;
    e->action = 1;
    if (taskSubStep == 4) {
        if (offset < -0x90) {
            offset = offset + 8;
        }
    } else {
        if (offset > -0xc0) {
            offset = offset - 8;
        }
    }
    displayState.bg[0].scrollY = offset;
}

// oplogo_kentama (0x0206884c): the sword-ball sprite of the opening logo; appears at (0x80, 0x60) and removes itself after 8 frames.
void oplogo_kentama(Entity *e) {
    switch (e->action) {
    case 0:
        *(u32 *)&e->spriteSettings |= 0x2000; // sets bit 5 of the b8 field
        e->spriteSettings.draw = 2;
        e->action++;
        e->spriteSettings.drawList = 0;
        e->spriteSettings.oamPriority = 1;
        e->x.HALF.HI = 0x80;
        e->y.HALF.HI = 0x60;
        e->timer = 8;
        InitAnimationForceUpdate(e, (u8)(8 + e->type2));
        break;
    case 1:
        if (--e->timer != 0) {
            break;
        }
        PutObjWork(e);
        break;
    }
}

// Runs the handler of the current action of a sword light (kenhikari).
void oplogo_kenhikari(Entity *e) {
    oplogo_kenhikariTable[e->action](e);
}

// kenhikari_init, 0x020688f4: opening logo light; the start delay comes from the table indexed by type2.
void kenhikari_init(Entity *e) {
    e->action++;
    *(u32 *)&e->spriteSettings |= 0x2000;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 0;
    e->x.HALF.HI = 0x9b;
    e->y.HALF.HI = 0x6c;
    e->subtimer = 0x32 - kenhikari_timerTable[e->type2];
    e->timer = e->subtimer;
    VARS(Vars_Kenhikari, e)->moveCounter = 0;
    VARS(Vars_Kenhikari, e)->angleA = 0;
    VARS(Vars_Kenhikari, e)->angleB = 0;
    VARS(Vars_Kenhikari, e)->angleC = 0;
    VARS(Vars_Kenhikari, e)->phase = 0;
    InitAnimationForceUpdate(e, e->type2 + 4);
}

// kenhikari_move, 0x0206897c: moves the light along a circle (rotation by the sine table), then advances the three phase
// counters by a fraction of the start delay. After the first stage (phase 1) the light is removed when moveCounter
// reaches 0x4000.
void kenhikari_move(Entity *e) {
    Vars_Kenhikari *v;
    s32 xTerm;
    s32 yTerm;
    s32 scaleA;
    s32 s4;
    s32 s5;
    s32 s6;
    s64 t;
    u16 moveCounter;
    UpdateAnimationSingleFrame(e);
    v = VARS(Vars_Kenhikari, e);
    moveCounter = v->moveCounter;
    t = (s64)sinCosTable[(moveCounter >> 4) * 2] * -0x42000 + 0x800;
    xTerm = (s32)(t >> 12);
    t = (s64)sinCosTable[(moveCounter >> 4) * 2] * -0x5b000 + 0x800;
    yTerm = (s32)(t >> 12);
    switch (e->type2) {
    case 0:
        s6 = v->angleB;
        s4 = data_020ca7fc[0x64 / 2];
        s5 = data_020ca7fc[0x66 / 2];
        break;
    case 1:
        s6 = v->angleA;
        s4 = -sinCosTable[(v->angleB >> 4) * 2];
        s5 = -sinCosTable[(v->angleB >> 4) * 2 + 1];
        break;
    case 2:
        s6 = v->angleA;
        s4 = data_020cc7fc[0x64 / 2];
        s5 = data_020cc7fc[0x66 / 2];
        break;
    case 3:
        s6 = v->angleB;
        s4 = data_020ca7fc[0x64 / 2];
        s5 = data_020ca7fc[0x66 / 2];
        break;
    }
    scaleA = (s32)(((s64)sinCosTable[(s6 >> 4) * 2] * 0x20000 + 0x800) >> 12);
    s4 = (s32)(((s64)s4 * scaleA + 0x800) >> 12);
    s5 = (s32)(((s64)s5 * scaleA + 0x800) >> 12);
    e->x.HALF.HI = ((xTerm + s4) >> 12) + 0x9b;
    e->y.HALF.HI = ((yTerm + s5) >> 12) + 0x6c;
    if (v->phase == 0) {
        v->moveCounter += (u16)_s32_div_f(0x1300, (u32)e->subtimer >> 1);
        if (v->moveCounter >= 0x1300) {
            v->phase++;
        }
    } else {
        v->moveCounter += (u16)_s32_div_f(0x2d00, (u32)e->subtimer >> 1);
        if (v->moveCounter >= 0x4000) {
            PutObjWork(e);
        }
    }
    v->angleA += (u16)_s32_div_f(0x8000, e->subtimer);
    if (v->angleA >= 0x8000) {
        v->angleA = 0x8000;
    }
    v->angleB += (u16)_s32_div_f(0x10000, e->subtimer);
    v->angleC += (u16)_s32_div_f(0x20000, e->subtimer);
    e->timer--;
    if (e->timer == 0) {
        v->angleB = 0;
        v->angleC = 0;
    }
}
