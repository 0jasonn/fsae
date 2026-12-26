#include "engine/functions.h"
#include "global.h"
#include "actor/object/set43.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"
#include "actor/object/set43_actions.h"
#include "actor/object/object_handlers.h"

// set43.cpp: 0x0206c894 .. 0x0206cb84, 6 functions. Address -> name:
//   0x0206c894 Set43, 0x0206c8b0 set43_init, 0x0206ca20 set43_wait, 0x0206ca4c set43_kasoku, 0x0206cac8 set43_move,
//   0x0206cb1c set43_gensoku

// Set43 family (module set43), 0x0206c894 .. 0x0206c8b0 (set43_init, 0x0206c8b0, is not attempted yet).
// Address -> name: 0x0206c894 Set43

void Set43(Entity *e) {
    set43Table[e->action](e);
}

// set43_init, 0x0206c8b0: sets up the wind/current area from the type bits: counter, map cell attribute pointer, speed,
// direction, and the area rectangle (a 0x10 wide strip in front of the actor).
void set43_init(Entity *e) {
    u8 type;
    Vars_Set43 *v = VARS(Vars_Set43, e);
    BG_BUFF_ *bg;

    e->spriteSettings.draw = 1;
    v->savedCounter = 0x3c * e->timer;
    v->waitCounter = v->savedCounter;
    e->timer = 0x10;
    e->subtimer = 0;
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    v->cellAttr = &bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    v->limit = (e->type >> 4) & 3;
    e->speed = data_020dab6c[v->limit];
    if ((e->type & 8) == 0) {
        e->action = 2;
    } else {
        e->action = 1;
        v->typeBits = ParseTypeBits(e->type2);
    }
    type = e->type;
    v->flag = (type >> 6) & 1;
    v->reverse = (type >> 2) & 1;
    e->type = 3 & type;
    e->direction = ((e->type) ^ 2) << 3;
    InitAnimationForceUpdate(e, e->type << 2);
    switch (e->type) {
    case 0:
    case 2:
        v->areaX = e->x.HALF.HI - 0x10;
        v->areaY = e->y.HALF.HI;
        v->areaWidth = 0x20;
        break;
        break;
    case 1:
    case 3:
        v->areaX = e->x.HALF.HI;
        v->areaY = e->y.HALF.HI - 0x10;
        v->areaHeight = 0x20;
    }
}

// Set43 family (module set43), 0x0206ca20 .. 0x0206ca4c.
// Address -> name: 0x0206ca20 set43_wait

void set43_wait(Entity *e) {
    if (switchcheck(e) != 0) {
        e->action = 2;
        if (VARS(Vars_Set43, e)->flag != 0) {
            e->linkedEntity = NULL;
        }
    }
}

// set43_kasoku (0x0206ca4c): after the wait counter ran out it steps the animation up every 16 frames until
// subtimer reaches the limit, then switches to action 3.
void set43_kasoku(Entity *e) {
    u8 current;

    if (VARS(Vars_Set43, e)->waitCounter != 0) {
        VARS(Vars_Set43, e)->waitCounter--;
        return;
    }
    e->timer--;
    if (e->timer == 0) {
        current = e->subtimer;
        e->timer = 0x10;
        if (current >= VARS(Vars_Set43, e)->limit) {
            e->action = 3;
            e->subtimer = VARS(Vars_Set43, e)->limit;
        } else {
            e->subtimer++;
            InitAnimationForceUpdate(e, (e->type << 2) + e->subtimer);
        }
    }
    UpdateAnimationSingleFrame(e);
}

// Set43 family (module set43), 0x0206cac8 .. 0x0206cb1c.
// Address -> name: 0x0206cac8 set43_move

void set43_move(Entity *e) {
    if ((frameCounter.frame & 0x3f) == 0) {
        setwind(e);
    }
    if (e->linkedEntity != NULL) {
        if (switchcheck(e) == 0) {
            e->action = 4;
        }
    }
    plmove(e);
    UpdateAnimationSingleFrame(e);
}

// 0x0206cb1c set43_gensoku (original name): counts the animation steps down every 16 frames, then returns to action 1.

void set43_gensoku(Entity *e) {
    if (--e->timer == 0) {
        e->timer = 0x10;
        if (0 == e->subtimer) {
            e->action = 1;
            VARS(Vars_Set43, e)->waitCounter = VARS(Vars_Set43, e)->savedCounter;
        } else {
            e->subtimer--;
            InitAnimationForceUpdate(e, (e->type << 2) + e->subtimer);
        }
    }
    UpdateAnimationSingleFrame(e);
}
