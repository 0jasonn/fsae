#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "actor/enemy/em1b.h"

extern const s8 em1b_dirDeltaTable[]; // em1b_dirDeltaTable, two entries (-1, +1)

#include "engine/frame_counter.h"
void ofsset(Entity *e); // em1b_2 is not the unit that defines it, see the note in the report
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

// Type 1 movement: follows the trail stored in this entity by the parent (ofsset in the next unit), updates the animation.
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
