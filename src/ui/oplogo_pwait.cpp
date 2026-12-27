#include "engine/functions.h"
#include "engine/local_player_index.h"
#include "global.h"
#include "engine/blend_request.h"
#include "engine/effect_state.h"
#include "actor/object/you.h"
#include "engine/irq.h"
#include "engine/display_state.h"
#include "actor/object/object_handlers.h"
#include "actor/object/kenhikari.h"
#include "engine/objaffine.h"

// Opening logo objects: the "you" object, the button, the press prompt, the information layer and the sword lights.

// Opening logo "you" and button objects, 0x02068494 to 0x020686a0 + 0x74 (you_move .. button_move).
extern EntityFunc oplogo_buttonTable[];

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

extern EntityFunc oplogo_kenhikariTable[];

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
