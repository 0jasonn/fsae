#ifndef ACTOR_OBJECT_TAMA06_H
#define ACTOR_OBJECT_TAMA06_H

// Declarations for the Tama06 actor family (src/actor/object/tama06.cpp).
#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "engine/frame_counter.h"

// The pieces made by tama06_init: the second and third piece point at the first one.
typedef struct Vars_Tama06Piece {
    /* 00 */ u8 unk_00[0x74];
    /* 74 */ Entity *linkedPiece;
} Vars_Tama06Piece;

// Position record of tama06_move: the target copied from the parent's x/y.
typedef struct Vars_Tama06Move {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ s16 targetX;
    /* 7a */ s16 targetY;
} Vars_Tama06Move;

void tama06_type1_move(Entity *e);
void tama06_type2_move(Entity *e);
void type0PosSet(Entity *e); // original name type0PosSet(OBJ_WORK_*), defined later in this family
void type0AttackPosSet(Entity *e);
void type0PosSetR(Entity *e, u8 a); // original name type0PosSetR(OBJ_WORK_*, unsigned char)
void type0WaitPosSet(Entity *e); // original name type0WaitPosSet(OBJ_WORK_*) // original name type0AttackPosSet(OBJ_WORK_*), defined later in this family

extern const s16 trigTable[]; // sine/cosine table, 0x40 entries apart (symbols.txt trigTable)

#endif
