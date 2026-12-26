#include "engine/functions.h"
#include "actor/object/tama06.h"

// tama06 family (type1 and type2 pieces), address -> name (original names from symbols.txt):
//   0x0207f120 tama06_type1, 0x0207f13c tama06_type1_init, 0x0207f180 tama06_type1_move,
//   0x0207f230 tama06_type2, 0x0207f24c tama06_type2_init
//   tama06_type2_move 0x0207f290

// tama06_type1, 0x0207f120. Runs the action of the current state.
void tama06_type1(Entity *e) {
    tama06_type1Actions[e->action](e);
}

// tama06_type1_init, 0x0207f13c. Starts action 1 with z -4 and the sprite priority 3, then moves the piece.
void tama06_type1_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = 1 - 5;
    e->drawFlags.sortPriority = 3;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, 1);
    tama06_type1_move(e);
}

// tama06_type1_move, 0x0207f180. Places the piece relative to the parent: by the offset table of the parent's frame
// and animation, or by the 6-entry table while the parent is in action 4.
void tama06_type1_move(Entity *e) {
    Entity *parent;
    parent = e->parent;
    if (parent->action != 4) {
        e->x.HALF.HI = parent->x.HALF.HI + tama06_type1Offsets[parent->frame + parent->animationState * 8];
        e->y.HALF.HI = parent->y.HALF.HI + tama06_type1Offsets[parent->frame + parent->animationState * 8 + 1];
    } else {
        e->x.HALF.HI = parent->x.HALF.HI + tama06_type1ActionOffsets[parent->animationState * 6 + (parent->frame & 0xf)];
        e->y.HALF.HI = parent->y.HALF.HI + tama06_type1ActionOffsets[parent->animationState * 6 + (parent->frame & 0xf) + 1];
    }
}

// tama06_type2, 0x0207f230. Runs the action of the current state.
void tama06_type2(Entity *e) {
    tama06_type2Actions[e->action](e);
}

// tama06_type2_init, 0x0207f24c. Same start as tama06_type1_init, then moves the piece as a type 2.
void tama06_type2_init(Entity *e) {
    e->action = 1;
    e->z.HALF.HI = 1 - 5;
    e->drawFlags.sortPriority = 3;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, 1);
    tama06_type2_move(e);
}

// tama06_type2_move, 0x0207f290. Places a type 2 or 3 piece between its linked piece and the child, one third of the
// way (type 3: two thirds).
void tama06_type2_move(Entity *e) {
    Entity *linked;
    Entity *child;
    s16 stepX;
    s16 stepY;
    linked = VARS(Vars_Tama06Piece, e)->linkedPiece;
    child = e->child;
    stepX = (child->x.HALF.HI - linked->x.HALF.HI) / 3;
    stepY = (child->y.HALF.HI - linked->y.HALF.HI) / 3;
    switch (e->type) {
    case 2:
        e->x.HALF.HI = linked->x.HALF.HI + stepX;
        e->y.HALF.HI = linked->y.HALF.HI + stepY;
        break;
    case 3:
        e->x.HALF.HI = linked->x.HALF.HI + stepX * 2;
        e->y.HALF.HI = linked->y.HALF.HI + stepY * 2;
        break;
    }
}

// tama06 family, type0 position helpers, address -> name (original names from symbols.txt):
//   0x0207f31c type0PosSet, 0x0207f3f0 type0WaitPosSet, 0x0207f434 type0AttackPosSet

// type0PosSet, 0x0207f31c. Places the piece at the parent's position moved by the direction's scale and sine/cosine.
void type0PosSet(Entity *e) {
    s32 scale;
    scale = tama06_radiusByDirection[e->direction];
    e->x.HALF.HI = e->parent->x.HALF.HI + ((scale * trigTable[e->direction * 8]) >> 8);
    e->y.HALF.HI = e->parent->y.HALF.HI - 8 - ((scale * trigTable[e->direction * 8 + 0x40]) >> 8);
}

// tama06 family, type0 position helpers, address -> name (original names from symbols.txt):
//   0x0207f37c type0PosSetR, 0x0207f3f0 type0WaitPosSet, 0x0207f434 type0AttackPosSet

// Positions the piece around its parent using the supplied radius and direction.
void type0PosSetR(Entity *e, u8 radius) {
    s32 scale;
    s32 product;
    s8 scaledRadius;

    scale = tama06_radiusByDirection[e->direction];
    product = scale * radius;
    scaledRadius = product / 16;
    e->x.HALF.HI = e->parent->x.HALF.HI + ((scaledRadius * trigTable[e->direction * 8]) >> 8);
    e->y.HALF.HI = e->parent->y.HALF.HI - 8 - ((scaledRadius * trigTable[e->direction * 8 + 0x40]) >> 8);
}

// type0WaitPosSet, 0x0207f3f0. Places the piece at the parent's position plus the offset of its animation.
void type0WaitPosSet(Entity *e) {
    e->x.HALF.HI = e->parent->x.HALF.HI + tama06_waitOffsets[e->parent->animationState * 2];
    e->y.HALF.HI = e->parent->y.HALF.HI + tama06_waitOffsets[e->parent->animationState * 2 + 1];
}

// type0AttackPosSet, 0x0207f434. Moves the piece by how far the parent moved since the last call, then saves the
// parent's position.
void type0AttackPosSet(Entity *e) {
    e->x.HALF.HI = e->x.HALF.HI + (s16)(e->parent->x.HALF.HI - (u16)VARS(Vars_Tama06Move, e)->targetX);
    e->x.HALF.HI = e->x.HALF.HI + (s16)(e->parent->y.HALF.HI - (u16)VARS(Vars_Tama06Move, e)->targetY);
    VARS(Vars_Tama06Move, e)->targetX = e->parent->x.HALF.HI;
    VARS(Vars_Tama06Move, e)->targetY = e->parent->y.HALF.HI;
}
