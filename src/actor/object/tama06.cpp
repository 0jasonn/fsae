#include "engine/functions.h"
#include "actor/object/tama06.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor tama06: the thrown piece that circles and lashes out from its parent, and the three pieces that link the two.

void tama06_init(Entity *e);
void tama06_move(Entity *e);
void tama06_attackInit(Entity *e);
void tama06_attack(Entity *e);
void tama06_attackWait(Entity *e);
void tama06_attackEnd(Entity *e);
void tama06_rlittle(Entity *e);
void tama06_wait(Entity *e);
void tama06_type0(Entity *e);
void tama06_type1(Entity *e);
void tama06_type2(Entity *e);
void tama06_type2_init(Entity *e);
void tama06_type1_init(Entity *e);

// Scale per direction for the type0 position helpers
static const s8 tama06_radiusByDirection[] = {
    17, 18, 20, 22, 24, 27, 30, 33, 37, 35, 33, 31, 29, 28, 27, 26, 26, 26, 27, 28, 29, 31, 33, 35, 37, 33, 30, 27,
    24, 22, 20, 18,
};
// Indexed by e->action
static const EntityFunc tama06_type0Actions[] = {
    tama06_init, tama06_move, tama06_attackInit, tama06_attack, tama06_attackWait, tama06_attackEnd, tama06_rlittle,
    tama06_wait, tama06_rlarge,
};
// (x, y) offsets of the type 1 pieces while the parent is in action 4
static const s8 tama06_type1ActionOffsets[] = {
    10, -2, 6, -14, 5, -15, -6, -14, 5, -5, 18, 4, -4, -17, -7, -6, -3, 14, 6, -14, -5, -5, -18, 4,
};
// Indexed by e->type
static const EntityFunc tama06_typeActions[] = {tama06_type0, tama06_type1, tama06_type2, tama06_type2};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 tama06_anim0[] = {0, 255, 0, 0x80};
static const u8 tama06_anim1[] = {1, 255, 0, 0x80};

static const EntityFunc tama06_type2Actions[] = {tama06_type2_init, tama06_type2_move}; // Indexed by e->action
static const EntityFunc tama06_type1Actions[] = {tama06_type1_init, tama06_type1_move}; // Indexed by e->action
// (x, y) offsets of type0WaitPosSet, per animationState of the parent
static const s8 tama06_waitOffsets[] = {8, -9, 2, -10, -4, -8, 2, -5};
// (x, y) offsets of the type 1 pieces by frame and animation
static const s8 tama06_type1Offsets[] = {
    6, -10, 8, -7, 11, -10, 8, -11, 2, -10, -10, -8, -2, -5, 7, -7, -2, -11, -6, -14, -9, -11, -7, -4, 2, -5, 10, -8,
    -2, -10, -7, -7,
};
// (x, y) attack target, per animationState of the parent
static const s8 tama06_attackTargetOffsets[] = {0, 48, -48, 0, 0, -48, 48, 0};
static const u8 tama06_hitbox[] = {0, 0, 0, 0, 0, 0, 5, 5}; // hitbox of the Tama06 pieces
extern const u8 *const tama06_anims[] = {tama06_anim0, tama06_anim1};

// Tama06, 0x0207ead4. Removes the actor when its parent is dead; otherwise runs the state of its type, copies the
// parent's layer and sprite priority bits, and sets the sprite flag depending on the child and the frame counter.
void Tama06(Entity *e) {
    if (e->parent->health != 0) {
        tama06_typeActions[e->type](e);
        e->spriteSettings.oamPriority = e->parent->spriteSettings.oamPriority;
        e->spriteSettings.drawList = 1;
        e->layer = e->parent->layer;
        if (e->type == 0) {
            return;
        }
        if (e->child->action != 7 && frameCounter.frame % 3 + 1 == e->type) {
            e->spriteSettings.draw = 1;
        } else {
            e->spriteSettings.draw = 0;
        }
    } else {
        PutObjWork(e);
    }
}

// tama06_type0, 0x0207eba0. Runs the action of the current state.
void tama06_type0(Entity *e) {
    tama06_type0Actions[e->action](e);
}

// tama06_init, 0x0207ebbc. Makes the three pieces (kinds 1 to 3) as objects linked to this actor and registers them.
void tama06_init(Entity *e) {
    Entity *piece1;
    Entity *piece2;
    Entity *piece3;
    piece1 = GetObjWork();
    if (piece1 == 0) {
        return;
    }
    piece2 = GetObjWork2(piece1);
    if (piece2 == 0) {
        return;
    }
    piece3 = GetObjWork2(piece2);
    if (piece3 == 0) {
        return;
    }
    piece1->objKind = 4;
    piece2->objKind = 4;
    piece3->objKind = 4;
    piece1->objId = 6;
    piece2->objId = 6;
    piece3->objId = 6;
    piece1->type = 1;
    piece2->type = 2;
    piece3->type = 3;
    piece1->parent = e->parent;
    piece2->parent = e->parent;
    piece3->parent = e->parent;
    piece1->child = e;
    piece2->child = e;
    piece3->child = e;
    VARS(Vars_Tama06Piece, piece2)->linkedPiece = piece1;
    VARS(Vars_Tama06Piece, piece3)->linkedPiece = piece1;
    ObjPosCopy(e, piece1);
    ObjPosCopy(e, piece2);
    ObjPosCopy(e, piece3);
    RegistObjWork(5, piece1);
    RegistObjWork(5, piece2);
    RegistObjWork(5, piece3);
    e->action = 1;
    e->groundFxOffsetY = 8;
    e->z.HALF.HI = 8 - 12;
    e->spriteSettings.draw = 1;
    e->hitbox = tama06_hitbox;
    e->drawFlags.sortPriority = 3;
    e->statusFlags = e->statusFlags | 0x80;
    UpdateSpriteForCollisionLayer(e);
    InitAnimationForceUpdate(e, 0);
}

// Circles the parent. Starts the attack (action 2) when bit 0 of the parent's subtimer is set and the piece is on the
// matching side.
void tama06_move(Entity *e) {
    Entity *parent;
    parent = e->parent;
    if ((parent->subtimer & 1) != 0 && ((parent->animationState - 1) & 3) << 3 == e->direction) {
        e->action = 2;
        e->direction = (e->direction - 8) & 0x1f;
        e->speed = 0x700;
        VARS(Vars_Tama06Move, e)->targetX = parent->x.HALF.HI;
        VARS(Vars_Tama06Move, e)->targetY = parent->y.HALF.HI;
        type0PosSet(e);
        return;
    }
    type0PosSet(e);
    e->direction = (e->direction - 1) & 0x1f;
}

// tama06_attackInit, 0x0207ed7c. Starts the attack: aims at the spot in front of the parent (a table offset from its
// position) and dashes when the direction to the parent matches its animation; the parent's subtimer gets bit 1.
void tama06_attackInit(Entity *e) {
    s16 targetX;
    s16 targetY;
    type0AttackPosSet(e);
    {
        Entity *parent = e->parent;
        const s8 *offset = tama06_attackTargetOffsets + parent->animationState * 2;
        targetX = parent->x.HALF.HI + offset[0];
        targetY = parent->y.HALF.HI + offset[1];
    }
    TurnDirectionToward(e, CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, targetX, targetY));
    TurnDirectionToward(e, CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, targetX, targetY));
    MoveDir(e);
    if (CalculateDirectionTo(e->x.HALF.HI, e->y.HALF.HI, e->parent->x.HALF.HI, e->parent->y.HALF.HI) != e->parent->animationState << 3) {
        return;
    }
    e->action = 3;
    e->speed = 0x700;
    e->direction = ((e->parent->animationState << 3) + 8) & 0x18;
    e->parent->subtimer = e->parent->subtimer | 2;
    EnqueueSFX(0x61);
}

// tama06_attack, 0x0207ee74. Aims the piece at the parent's direction and slows it down; when the speed drops below
// 0x440 it changes to action 4 with a timer of 0x18.
void tama06_attack(Entity *e) {
    type0AttackPosSet(e);
    TurnDirectionToward(e, (u8)(e->parent->animationState << 3));
    TurnDirectionToward(e, (u8)(e->parent->animationState << 3));
    TurnDirectionToward(e, (u8)(e->parent->animationState << 3));
    TurnDirectionToward(e, (u8)(e->parent->animationState << 3));
    MoveDir(e);
    e->speed = e->speed - 0x24;
    if (e->speed < 0x440) {
        e->action = 4;
        e->timer = 0x18;
    }
}

// tama06_attackWait, 0x0207ef0c. Counts the timer down; at zero it changes to action 5 with speed 0x400 and sets bit 1
// of the parent's subtimer.
void tama06_attackWait(Entity *e) {
    type0AttackPosSet(e);
    e->timer = e->timer - 1;
    if (e->timer != 0) {
        return;
    }
    e->action = 5;
    e->speed = 0x400;
    e->parent->subtimer = e->parent->subtimer | 2;
}

// tama06_attackEnd, 0x0207ef50. Speeds the piece up to 0x800 and steers it back to the parent's animation direction.
// When it is within 8 pixels of its old position it changes to action 6 and sets bit 7 of the parent's subtimer;
// otherwise it turns toward the position it moved to and keeps moving.
void tama06_attackEnd(Entity *e) {
    u16 oldX;
    u16 oldY;
    if (e->speed < 0x800) {
        e->speed = e->speed + 0x20;
    }
    oldX = e->x.HALF.HI;
    oldY = e->y.HALF.HI;
    e->direction = ((e->parent->animationState << 3) - 8) & 0x18;
    type0PosSet(e);
    if ((u16)(e->x.HALF.HI - oldX + 8) <= 0x10) {
        e->x.HALF.HI = oldX;
        e->y.HALF.HI = oldY;
        e->action = 6;
        e->timer = 0x20;
        e->parent->subtimer = e->parent->subtimer | 0x80;
        return;
    }
    e->direction = CalculateDirectionTo((s16)oldX, (s16)oldY, e->x.HALF.HI, e->y.HALF.HI);
    e->x.HALF.HI = oldX;
    e->y.HALF.HI = oldY;
    MoveDir(e);
}

// tama06_rlittle, 0x0207f010. Turns the piece by a step of the timer, counts the timer down and, when it is nearly out,
// waits in action 7 with the sound 0x30.
void tama06_rlittle(Entity *e) {
    u8 timer;
    type0PosSetR(e, e->timer >> 1);
    e->direction = (e->direction - 1) & 0x1f;
    e->timer = e->timer - 1;
    timer = e->timer;
    if (timer >= 8) {
        return;
    }
    e->action = 7;
    e->timer = 0x96;
    e->groundFxOffsetY = 0;
    e->statusFlags = e->statusFlags & 0x7f;
    type0WaitPosSet(e);
    EnqueueSFX(0x30);
}

// tama06_wait, 0x0207f088. Counts the timer down; at zero it changes to action 8 and sets bit 7 of the flags.
void tama06_wait(Entity *e) {
    type0WaitPosSet(e);
    e->timer = e->timer - 1;
    if (e->timer != 0) {
        return;
    }
    e->action = 8;
    e->timer = 4;
    e->groundFxOffsetY = 8;
    e->statusFlags = e->statusFlags | 0x80;
}

// Circles the parent on a growing radius (rlarge: rotate large) until the timer reaches 0x80, then goes back to action
// 1 and clears the parent's subtimer.
void tama06_rlarge(Entity *e) {
    type0PosSetR(e, e->timer >> 3);
    e->direction = (e->direction - 1) & 0x1f;
    e->timer++;
    if (e->timer >= 0x80) {
        e->action = 1;
        e->parent->subtimer = 0;
    }
}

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

// type0PosSet, 0x0207f31c. Places the piece at the parent's position moved by the direction's scale and sine/cosine.
void type0PosSet(Entity *e) {
    s32 scale;
    scale = tama06_radiusByDirection[e->direction];
    e->x.HALF.HI = e->parent->x.HALF.HI + ((scale * trigTable[e->direction * 8]) >> 8);
    e->y.HALF.HI = e->parent->y.HALF.HI - 8 - ((scale * trigTable[e->direction * 8 + 0x40]) >> 8);
}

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

// Moves the piece along with the parent since the last call (both differences are added to x) and saves the parent's
// position.
void type0AttackPosSet(Entity *e) {
    e->x.HALF.HI = e->x.HALF.HI + (s16)(e->parent->x.HALF.HI - (u16)VARS(Vars_Tama06Move, e)->targetX);
    e->x.HALF.HI = e->x.HALF.HI + (s16)(e->parent->y.HALF.HI - (u16)VARS(Vars_Tama06Move, e)->targetY);
    VARS(Vars_Tama06Move, e)->targetX = e->parent->x.HALF.HI;
    VARS(Vars_Tama06Move, e)->targetY = e->parent->y.HALF.HI;
}
