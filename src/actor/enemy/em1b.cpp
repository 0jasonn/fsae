#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em1b.h"
#include "engine/frame_counter.h"

// Actor em1b: a chain of a head (type 0) and three parts (types 1 to 3) that follow the path of the one before.

void ofsset(Entity *e);

void em1b_type0(Entity *e);
void em1b_type1(Entity *e);
void em1b_type0_move(Entity *e);
void em1b_type1_move(Entity *e);
void type0_normal(Entity *e);
void type0_damage(Entity *e);

static const EntityFunc em1b_typeActions[] = {em1b_type0, em1b_type1, em1b_type1, em1b_type1}; // indexed by e->type
static const u8 em1b_otherHitbox[] = {0, 0, 0, 0, 0, 0, 2, 2}; // used for the other types
static const EntityFunc em1b_type0NormalActions[] = {em1b_type0_init, em1b_type0_move}; // indexed by e->action
static const s8 em1b_dirDeltaTable[] = {1, -1}; // two entries (-1, +1)
static const EntityFunc em1b_type1Actions[] = {em1b_type1_init, em1b_type1_move}; // indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em1b_anim0[] = {0, 8, 0, 0x40, 1, 8, 0, 0xc0, 8, 0};
static const u8 em1b_anim1[] = {7, 8, 0, 0x40, 8, 8, 0, 0xc0, 8, 0};
static const u8 em1b_anim2[] = {14, 8, 0, 0x40, 15, 8, 0, 0xc0, 8, 0};
static const u8 em1b_anim3[] = {7, 8, 2, 0x40, 8, 8, 2, 0xc0, 8, 0};
static const u8 em1b_anim4[] = {0, 8, 2, 0x40, 1, 8, 2, 0xc0, 8, 0};
static const u8 em1b_anim5[] = {7, 8, 3, 0x40, 8, 8, 3, 0xc0, 8, 0};
static const u8 em1b_anim6[] = {14, 8, 1, 0x40, 15, 8, 1, 0xc0, 8, 0};
static const u8 em1b_anim7[] = {7, 8, 1, 0x40, 8, 8, 1, 0xc0, 8, 0};
static const u8 em1b_anim8[] = {2, 8, 0, 0, 3, 8, 0, 0x80, 8, 0};
static const u8 em1b_anim9[] = {9, 8, 0, 0, 10, 8, 0, 0x80, 8, 0};
static const u8 em1b_anim10[] = {16, 8, 0, 0, 17, 8, 0, 0x80, 8, 0};
static const u8 em1b_anim11[] = {9, 8, 2, 0, 10, 8, 2, 0x80, 8, 0};
static const u8 em1b_anim12[] = {2, 8, 2, 0, 3, 8, 2, 0x80, 8, 0};
static const u8 em1b_anim13[] = {9, 8, 3, 0, 10, 8, 3, 0x80, 8, 0};
static const u8 em1b_anim14[] = {16, 8, 1, 0, 17, 8, 1, 0x80, 8, 0};
static const u8 em1b_anim15[] = {9, 8, 1, 0, 10, 8, 1, 0x80, 8, 0};
static const u8 em1b_anim16[] = {4, 8, 0, 0, 5, 8, 0, 0x80, 8, 0};
static const u8 em1b_anim17[] = {11, 8, 0, 0, 12, 8, 0, 0x80, 8, 0};
static const u8 em1b_anim18[] = {18, 8, 0, 0, 19, 8, 0, 0x80, 8, 0};
static const u8 em1b_anim19[] = {11, 8, 2, 0, 12, 8, 2, 0x80, 8, 0};
static const u8 em1b_anim20[] = {4, 8, 2, 0, 5, 8, 2, 0x80, 8, 0};
static const u8 em1b_anim21[] = {11, 8, 3, 0, 12, 8, 3, 0x80, 8, 0};
static const u8 em1b_anim22[] = {18, 8, 1, 0, 19, 8, 1, 0x80, 8, 0};
static const u8 em1b_anim23[] = {11, 8, 1, 0, 12, 8, 1, 0x80, 8, 0};
static const u8 em1b_anim24[] = {6, 255, 0, 0x80, 4, 0};
static const u8 em1b_anim25[] = {13, 255, 0, 0x80, 4, 0};
static const u8 em1b_anim26[] = {20, 255, 0, 0x80, 4, 0};
static const u8 em1b_anim27[] = {13, 255, 2, 0x80, 4, 0};
static const u8 em1b_anim28[] = {6, 255, 2, 0x80, 4, 0};
static const u8 em1b_anim29[] = {13, 255, 3, 0x80, 4, 0};
static const u8 em1b_anim30[] = {20, 255, 1, 0x80, 4, 0};
static const u8 em1b_anim31[] = {13, 255, 1, 0x80, 4, 0};
extern const u8 *const em1b_anims[] = {
    em1b_anim0, em1b_anim1, em1b_anim2, em1b_anim3, em1b_anim4, em1b_anim5, em1b_anim6, em1b_anim7, em1b_anim8,
    em1b_anim9, em1b_anim10, em1b_anim11, em1b_anim12, em1b_anim13, em1b_anim14, em1b_anim15, em1b_anim16,
    em1b_anim17, em1b_anim18, em1b_anim19, em1b_anim20, em1b_anim21, em1b_anim22, em1b_anim23, em1b_anim24,
    em1b_anim25, em1b_anim26, em1b_anim27, em1b_anim28, em1b_anim29, em1b_anim30, em1b_anim31,
};

static const u8 em1b_hitbox[] = {0, 0, 6, 4, 4, 6, 6, 6}; // hitbox of the head (type 0)
static const u8 em1b_type1Hitbox[] = {0, 0, 0, 0, 0, 0, 4, 4}; // used when type == 1
// EnemyFunctionHandler table
static const EntityFunc em1b_type0Actions[] = {
    type0_normal, type0_damage, KnockbackMove, EmDie, GenericConfused, EnemyVanish,
};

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
