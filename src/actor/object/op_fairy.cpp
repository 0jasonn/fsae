#include "engine/functions.h"
#include "global.h"
#include "actor/object/op_fairy.h"
#include "actor/object/pot.h"
#include "game/demo_event_flags.h"

// Opening fairy actor (module op_fairy), with the dispatcher of the opening and ending demo objects (set object 0x5a)
// and the "!" mark and sword of the opening. The ending fairy also uses fairy_move and fairy_fuwafuwa.

extern const EntityFunc pot_typeHandlers[]; // handler per type
extern const EntityFunc op_fairy_states[]; // state table indexed by e->action

// Runs the demo object of e->type from pot_typeHandlers (op_fairy, op_bikkuri, op_sword, ed_fairy, ed_fairy_NoOp,
// ed_fin). (Provisional name.)
void pot_typeDispatch(Entity *e) {
    pot_typeHandlers[e->type](e);
}

// Opening fairy: runs the handler of the current action.
void op_fairy(Entity *e) {
    op_fairy_states[e->action](e);
}

// op_fairy_init, 0x0205f480: opening fairy; starts on the x position of its type2 at y = 0 with a random
// direction and the move bounds of its type2.
void op_fairy_init(Entity *e) {
    e->action++;
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.palette = e->type2 + 0xd;
    e->x.HALF.HI = op_fairy_startX[e->type2];
    e->y.HALF.HI = 0;
    e->direction = Random() & 0x1f;
    e->speed = 0x20;
    ObjAnimMoveSet(e, op_fairy_targets[e->type2], 0x78);
    InitAnimationForceUpdate(e, 0);
}

extern u8 op_fairy_dirJitter[4]; // direction offsets, indexed by Random() & 3

// Opening fairy fields past the shared header
typedef struct Vars_Fairy {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ s16 homeX; // position the fairy flies back to
    /* 62 */ s16 homeY;
} Vars_Fairy;

// Flies the set path; at its end remembers that point as home and starts hovering.
void fairy_move(Entity *e) {
    Vars_Fairy *v = VARS(Vars_Fairy, e);

    UpdateAnimationSingleFrame(e);
    if (ObjAnimMoveLine(e) == 0) {
        return;
    }
    e->action = e->action + 1;
    v->homeX = e->x.HALF.HI;
    v->homeY = e->y.HALF.HI;
}

// Hovers around home: steers back with random jitter when it leaves the 12 pixel box left of and above it, and bobs up
// and down. (fuwafuwa = floating softly.)
void fairy_fuwafuwa_05f560(Entity *e) {
    Vars_Fairy *v = VARS(Vars_Fairy, e);
    u8 timer;

    MoveDir(e);
    UpdateAnimationSingleFrame(e);
    if ((u16)(v->homeX - e->x.HALF.HI) > 0xc || (u16)(v->homeY - e->y.HALF.HI) > 0xc) {
        e->direction = CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, v->homeX, v->homeY);
        e->direction = (e->direction + op_fairy_dirJitter[Random() & 3]) & 0x1f;
    }
    timer = e->timer;
    e->z.HALF.HI = (s16)(((s32)trigTable[timer + 0x40] << 2) >> 8);
    e->timer = timer + 1;
}

// Animates and bobs fast while effectState.activeSlot is its type2, then goes back to hovering.
void fairy_talk(Entity *e) {
    u8 timer;

    UpdateAnimationSingleFrame(e);
    UpdateAnimationSingleFrame(e);
    timer = e->timer;
    e->z.HALF.HI = (s16)(((s32)trigTable[timer + 0x40] << 2) >> 8);
    e->timer = timer + 0x10;
    if (effectState.activeSlot != e->type2) {
        e->action = 2;
    }
}

// The "!" mark (bikkuri = surprise): plays a sound (which one depends on timer) and stays for type2 frames.
void op_bikkuri(Entity *e) {
    switch (e->action) {
    case 0:
        e->spriteSettings.draw = 1;
        e->spriteSettings.oamPriority = 0;
        e->action = e->action + 1;
        e->spriteSettings.drawList = 0;
        if (e->timer != 0) {
            SoundReq(0x21e);
        } else {
            SoundReq(0x1f6);
        }
        return;
    case 1:
        e->type2 = e->type2 - 1;
        if (e->type2 != 0) {
            return;
        }
        PutObjWork(e);
        return;
    }
}

// Sword of the opening: changes its picture on demoEventFlags bit 0 and is removed on bit 1.
void op_sword(Entity *e) {
    switch (e->action) {
    case 0:
        e->spriteSettings.draw = 1;
        e->spriteSettings.oamPriority = 2;
        e->action = e->action + 1;
        e->spriteSettings.drawList = 1;
        return;
    case 1:
        if ((demoEventFlags & 1) == 0) {
            return;
        }
        e->action = e->action + 1;
        e->frameIndex = 1;
        SoundReq(0x1f5);
        return;
    case 2:
        if ((demoEventFlags & 2) == 0) {
            return;
        }
        PutObjWork(e);
        return;
    }
}
