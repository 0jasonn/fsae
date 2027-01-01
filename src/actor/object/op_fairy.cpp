#include "engine/functions.h"
#include "global.h"
#include "actor/object/op_fairy.h"
#include "actor/object/pot.h"
#include "game/demo_event_flags.h"
#include "actor/object/ed_fairy.h"

// Demo objects of the opening and the ending (set object 0x5a): the opening fairies with the "!" mark and the sword,
// the ending fairies (which share fairy_move and fairy_fuwafuwa with them) and the "fin" sprite.

void fairy_move(Entity *e);
void fairy_fuwafuwa_05f560(Entity *e);
void fairy_talk(Entity *e);
void op_bikkuri(Entity *e);
void op_sword(Entity *e);
void ed_fairy_NoOp(Entity *e);
void ed_fin(Entity *e);
void fin_init(Entity *e);
void fin_move(Entity *e);

// Indexed by e->type
static EntityFunc set5a_typeActions[] = {op_fairy, op_bikkuri, op_sword, ed_fairy, ed_fairy_NoOp, ed_fin};
// Indexed by e->action
static EntityFunc op_fairy_states[] = {op_fairy_init, fairy_move, fairy_fuwafuwa_05f560, fairy_talk};
static u8 op_fairy_dirJitter[] = {0xfe, 0xff, 1, 2}; // direction offsets (-2, -1, 1, 2), indexed by Random() & 3
static EntityFunc ed_fin_states[] = {fin_init, fin_move}; // indexed by e->action
static EntityFunc ed_fairy_states[] = {ed_fairy_init, fairy_move, fairy_fuwafuwa_05f560}; // indexed by e->action

// Set object 0x5a: runs the demo object of e->type from set5a_typeActions (op_fairy,
// op_bikkuri, op_sword, ed_fairy, ed_fairy_NoOp, ed_fin).
void Set5a(Entity *e) {
    set5a_typeActions[e->type](e);
}

// Opening fairy: runs the handler of the current action.
void op_fairy(Entity *e) {
    op_fairy_states[e->action](e);
}

// op_fairy_init, 0x0205f480: opening fairy; starts on the x position of its type2 at y = 0 with a random
// direction and the move bounds of its type2.
void op_fairy_init(Entity *e) {
    static u16 op_fairy_startX[] = {8, 128, 248}; // start x by type2
    static u16 op_fairy_targets[][2] = {{72, 112}, {128, 112}, {184, 112}}; // where each fairy flies to, by type2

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

// Ending fairy: runs the handler of the current action.
void ed_fairy(Entity *e) {
    ed_fairy_states[e->action](e);
}

// ed_fairy_init, 0x0205f7a8: ending fairy; places itself on the point of its type2, remembers it as the home
// position and starts with a random direction.
void ed_fairy_init(Entity *e) {
    static u16 ed_fairy_positions[] = {128, 200, 100, 212, 156, 212}; // start point (x, y) by type2

    e->action = 2;
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.palette = e->type2 + 0xd;
    e->x.HALF.HI = ed_fairy_positions[e->type2 * 2];
    e->y.HALF.HI = ed_fairy_positions[e->type2 * 2 + 1];
    VARS(Vars_EdFairy, e)->homeX = e->x.HALF.HI;
    VARS(Vars_EdFairy, e)->homeY = e->y.HALF.HI;
    e->direction = Random() & 0x1f;
    e->speed = 0x20;
    InitAnimationForceUpdate(e, 0);
}

// Empty: type 4 of set5a_typeActions has nothing to do.
void ed_fairy_NoOp(Entity *e) {
}

// Runs the handler of the current action.
void ed_fin(Entity *e) {
    ed_fin_states[e->action](e);
}

// Scale of the fin, kept in the actor fields past the shared header
typedef struct Vars_Fin {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u16 scaleX;
    /* 72 */ u16 scaleY;
} Vars_Fin;

extern KnifeObjAffineSrcData scrollArgs; // affine source for ObjAffineSet2 (named in symbols.txt)

// Places the sprite at (0x80, 0xd0) with an affine slot, its vertical scale value at 0x800.
void fin_init(Entity *e) {
    Vars_Fin *v = VARS(Vars_Fin, e);
    u8 action = e->action + 1;

    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 0;
    e->action = action;
    e->spriteSettings.drawList = 0;
    e->x.HALF.HI = 0x80;
    e->y.HALF.HI = 0xd0;
    AllocAffineSlot(e);

    v->scaleX = 0x100;
    v->scaleY = 0x800;
    scrollArgs.data[0] = v->scaleX;
    scrollArgs.data[1] = v->scaleY;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}

// Lowers the vertical scale value by 0x20 a frame until it reaches 0x100 (normal size).
void fin_move(Entity *e) {
    Vars_Fin *v = VARS(Vars_Fin, e);
    u16 scaleY = v->scaleY;
    u16 scaleX;

    if (scaleY <= 0x100) {
        return;
    }
    scaleX = v->scaleX; // read before the store, as the original does
    v->scaleY = scaleY - 0x20;
    scrollArgs.data[0] = v->scaleX;
    scrollArgs.data[1] = v->scaleY;
    scrollArgs.data[2] = 0;
    ObjAffineSet2(&scrollArgs, e);
}
