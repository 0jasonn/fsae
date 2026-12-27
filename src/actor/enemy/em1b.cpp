#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em1b.h"
#include "engine/frame_counter.h"

// Actor em1b: a chain of a head (type 0) and three parts (types 1 to 3) that follow the path of the one before.

extern EntityFunc em1b_typeActions[];        // em1b_typeActions, indexed by e->type
extern EntityFunc em1b_type0Actions[];       // em1b_type0Actions, EnemyFunctionHandler table
extern EntityFunc em1b_type0NormalActions[]; // em1b_type0NormalActions, indexed by e->action

void ofsset(Entity *e);

// Runs the handler of the type: head or following part.
void Em1b(Entity *e) {
    em1b_typeActions[e->type](e);
}

// Per-frame update of the head: runs the handler for its condition, then records its step for the next part (ofsset).
void em1b_type0(Entity *e) {
    Vars_Em1b *vars = VARS(Vars_Em1b, e);

    vars->savedX = e->x.HALF.HI;
    vars->savedY = e->y.HALF.HI;
    EnemyFunctionHandler(e, em1b_type0Actions);
    ofsset(e);
}

// Normal condition of the head: runs the handler of the current action.
void type0_normal(Entity *e) {
    em1b_type0NormalActions[e->action](e);
}

// Damage handler of the head: gives all parts the same invincibility time, then the shared knockback.
void type0_damage(Entity *e) {
    Vars_Em1b *vars = VARS(Vars_Em1b, e);

    e->child->iframes = e->iframes;
    vars->child1->iframes = e->iframes;
    vars->child2->iframes = e->iframes;
    GenericKnockback(e, em1b_type0Actions);
}

// Creates the three parts, chained one behind the other, and starts the head in a random direction.
void em1b_type0_init(Entity *e) {
    Entity *first;
    Entity *second;
    Entity *third;

    e->statusFlags &= 0x7f;
    first = GetObjWork();
    if (first == NULL) {
        return;
    }
    second = GetObjWork2(first);
    if (second == NULL) {
        return;
    }
    third = GetObjWork2(second);
    if (third == NULL) {
        return;
    }
    e->y.HALF.LO = 3;
    first->objKind = 3;
    second->objKind = 3;
    third->objKind = 3;
    first->objId = 0x1b;
    second->objId = 0x1b;
    third->objId = 0x1b;
    first->type = 1;
    second->type = 2;
    third->type = 3;
    first->parent = e;
    second->parent = e;
    third->parent = e;
    first->child = second;
    second->child = third;
    third->child = NULL;
    ObjPosCopyOfs32(e, first, 0, 2);
    ObjPosCopyOfs32(e, second, 0, 1);
    ObjPosCopyOfs32(e, third, 0, 0);
    RegistObjWork(4, first);
    RegistObjWork(4, second);
    RegistObjWork(4, third);
    e->y.WORD += 3;
    e->child = first;
    e->spriteSettings.draw = 1;
    e->statusFlags |= 0x80;
    e->hitbox = em1b_hitbox;
    e->action = 1;
    e->timer = 1;
    e->subtimer = 1;
    VARS(Vars_Em1b, e)->child1 = second;
    VARS(Vars_Em1b, e)->child2 = third;
    e->direction = Random() & 0x1f;
    e->animationState = ((e->direction + 4) & 0x1c) >> 2;
    InitAnimationForceUpdate(e, e->animationState);
}

extern const s8 em1b_dirDeltaTable[]; // em1b_dirDeltaTable, two entries (-1, +1)

extern EntityFunc em1b_type1Actions[];   // em1b_type1Actions, indexed by e->action
extern const u8 em1b_type1Hitbox[];      // em1b_type1Hitbox, used when type == 1
extern const u8 em1b_otherHitbox[];      // em1b_otherHitbox, used for the other types

// Type 0 wander: turns the enemy every few frames and updates the walk animation.
void em1b_type0_move(Entity *e) {
    Vars_Em1b *vars = VARS(Vars_Em1b, e);
    u8 nextAnim;

    e->timer--;
    if (e->timer == 0) {
        e->timer = 4;
        e->subtimer--;
        if (e->subtimer == 0) {
            e->subtimer = 8;
            vars->dirDelta = em1b_dirDeltaTable[Random() & 1];
        }
        e->direction = (e->direction + vars->dirDelta) & 0x1f;
        nextAnim = ((e->direction + 4) & 0x1c) >> 2;
        if (nextAnim != e->animationState) {
            e->animationState = nextAnim;
            InitAnimationForceUpdate(e, nextAnim);
        }
    }
    if (ProcessMovement0Reflect(e) != 0) {
        InitAnimationForceUpdate(e, e->animationState = ((e->direction + 4) & 0x1c) >> 2);
    }
    UpdateAnimationSingleFrame(e);
}

// Type 1 wrapper: runs the action table, then copies the parent's sprite flags and layer.
void em1b_type1(Entity *e) {
    if (e->parent->next != NULL) {
        em1b_type1Actions[e->action](e);
        e->spriteSettings.oamPriority = e->parent->spriteSettings.oamPriority;
        e->spriteSettings.drawList = e->parent->spriteSettings.drawList;
        e->layer = e->parent->layer;
    } else {
        PutObjWork(e);
    }
}

// First animation of a type: each type has eight
static inline u8 em1b_getTypeAnim(u8 type) { return type << 3; }

// em1b_type1_init (0x0202f3e4): starts action 1; the eight trail points are off, all eight nibbles of frameAnims take the
// animation of the parent, which is also added to the first animation of the type
void em1b_type1_init(Entity *e) {
    Vars_Em1bType1 *vars = VARS(Vars_Em1bType1, e);
    u32 anim;

    e->action = 1;
    e->spriteSettings.draw = 1;
    e->hitbox = e->type == 1 ? em1b_type1Hitbox : em1b_otherHitbox;
    vars->trail[0] = 0x88;
    vars->trail[1] = 0x88;
    vars->trail[2] = 0x88;
    vars->trail[3] = 0x88;
    vars->trail[4] = 0x88;
    vars->trail[5] = 0x88;
    vars->trail[6] = 0x88;
    vars->trail[7] = 0x88;
    anim = e->parent->animationState;
    e->drawFlags.sortPriority = 1;
    vars->frameAnims = anim | (anim << 4) | (anim << 8) | (anim << 12) | (anim << 16) | (anim << 20) | (anim << 24) | (anim << 28);
    e->animationState = em1b_getTypeAnim(e->type) + (u8)anim;
    InitAnimationForceUpdate(e, e->animationState);
}

// Type 1 movement: follows the trail stored in this entity by the parent (see ofsset), updates the animation.
void em1b_type1_move(Entity *e) {
    Vars_Em1bType1 *vars = VARS(Vars_Em1bType1, e);
    u8 slot;
    u8 trailByte;
    u32 shift;
    u8 nextAnim;
    s8 dx;
    s8 dy;

    vars->savedX = e->x.HALF.HI;
    vars->savedY = e->y.HALF.HI;
    slot = (frameCounter.frame + 1) & 7;
    trailByte = vars->trail[slot];
    dx = (trailByte & 0xf) - 8;
    dy = ((trailByte & 0xf0) >> 4) - 8;
    e->x.HALF.HI += dx;
    e->y.HALF.HI += dy;
    shift = ((frameCounter.frame + 1) & 7) << 2;
    nextAnim = ((vars->frameAnims >> shift) & 7) + (e->type << 3);
    if (nextAnim != e->animationState) {
        e->animationState = nextAnim;
        InitAnimationForceUpdate(e, nextAnim);
    }
    if (e->type != 3) {
        ofsset(e);
    }
    UpdateAnimationSingleFrame(e);
}

// Stores this frame's step and facing in the trail of the next part, which repeats them eight frames later.
#pragma opt_common_subs off
void ofsset(Entity *e) {
    s32 dx;
    s32 dy;
    u8 slot;
    u8 shift;
    u32 mask;
    u32 anim;
    u32 word;

    if (e->child == NULL) {
        return;
    }
    dx = e->x.HALF.HI - VARS(Vars_Em1bType1, e)->savedX + 8;
    dy = e->y.HALF.HI - VARS(Vars_Em1bType1, e)->savedY + 8;
    slot = frameCounter.frame & 7;
    VARS(Vars_Em1bType1, e->child)->trail[slot] = (u8)((dx & 0xf) + (((u32)(dy << 28)) >> 24));
    shift = (frameCounter.frame & 7) << 2;
    mask = 0xf;
    mask = ~(mask << shift);
    anim = e->animationState & 7;
    word = VARS(Vars_Em1bType1, e->child)->frameAnims;
    VARS(Vars_Em1bType1, e->child)->frameAnims = (mask & word) | (anim << shift);
}

#pragma opt_common_subs reset
