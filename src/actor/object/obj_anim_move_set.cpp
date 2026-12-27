#include "engine/functions.h"
#include "global.h"

// Straight moves of an object to a target point (ObjAnimMoveSet, ObjAnimMoveLine).

typedef struct Vars_AnimMove {
    /* 00 */ u8 unk_00[0x76];
    /* 76 */ u8 phase;
    /* 77 */ u8 divisor;
    /* 78 */ s16 startX;
    /* 7a */ s16 startY;
    /* 7c */ s16 boundX;
    /* 7e */ s16 boundY;
} Vars_AnimMove;

// Starts a move from the current position to (bounds[0], bounds[1]) that takes flags frames (0 counts as 1);
// ObjAnimMoveLine steps it.
void ObjAnimMoveSet(Entity *e, const u16 *bounds, u8 flags) {
    if (flags == 0) {
        flags = 1;
    }
    VARS(Vars_AnimMove, e)->phase = 0;
    VARS(Vars_AnimMove, e)->divisor = flags;
    VARS(Vars_AnimMove, e)->startX = e->x.HALF.HI;
    VARS(Vars_AnimMove, e)->startY = e->y.HALF.HI;
    VARS(Vars_AnimMove, e)->boundX = bounds[0];
    VARS(Vars_AnimMove, e)->boundY = bounds[1];
}

// 0x020506d8 ObjAnimMoveLine (original name): one step of the straight move started by ObjAnimMoveSet. Returns nonzero
// when the move has ended.
int ObjAnimMoveLine(Entity *e) {
    Vars_AnimMove *v = VARS(Vars_AnimMove, e);
    if (v->phase >= v->divisor) {
        e->x.HALF.HI = v->boundX;
        e->y.HALF.HI = v->boundY;
        return 1;
    }
    s32 startX = v->startX;
    v->phase++;
    s32 diffX = v->boundX - startX;
    e->x.HALF.HI = startX + (s16)(((diffX * v->phase) << 8) / v->divisor >> 8);
    s32 startY = v->startY;
    s32 diffY = v->boundY - startY;
    e->y.HALF.HI = startY + (s16)(((diffY * v->phase) << 8) / v->divisor >> 8);
    return 0;
}
