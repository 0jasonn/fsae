#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"

// Ending "fin" sprite actor (module ed_fin).

extern const EntityFunc ed_fin_states[]; // state table indexed by e->action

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
