#include "engine/functions.h"
#include "global.h"
#include "actor/enemy/em13.h"
#include "types.h"
#include "actor/enemy/em00.h"

// Actor em0a, an object that rattles, leaves its place and flies at a player.

void em0a_normal(Entity *e);
void em0a_damage(Entity *e);
void em0a_init(Entity *e);
void em0a_gatagata(Entity *e);
void em0a_jump(Entity *e);
void em0a_wait(Entity *e);
void em0a_move(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 em0a_anim0[] = {
    0, 4, 0, 0, 1, 4, 0, 0, 2, 4, 0, 0, 3, 4, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0,
    2, 3, 0, 0, 3, 3, 0, 0, 0, 2, 0, 0, 1, 2, 0, 0, 2, 2, 0, 0, 3, 2, 0, 0,
    0, 1, 0, 1, 1, 1, 0, 1, 2, 1, 0, 1, 3, 1, 0, 0x81, 0x10, 0,
};

static const u8 em0a_hitbox[] = {0, 0xfc, 6, 3, 3, 6, 4, 4};
static const EntityFunc em0a_actions[] = {em0a_normal, em0a_damage, em0a_normal, EmDie, GenericConfused, EnemyVanish};
static const s8 em0aBobOffsets[] = {-1, 1, 1, -1}; // y offsets of the 4-step bob
extern const u8 *const em0a_anims[] = {em0a_anim0};

static const EntityFunc em0a_normalActions[] = {em0a_init, em0a_gatagata, em0a_jump, em0a_wait, em0a_move};

// Actor main of the em0a unit: a check of the counter, then the handler for the state of the entity.
void Em0a(Entity *e) {
    if (data_0212c540.unk_2 > 1) {
        ApplyEnemyEventFlags(e);
    }
    em0a_actions[GetNextFunction(e)](e);
}

// Normal state of em0a: runs the handler of the current action.
void em0a_normal(Entity *e) {
    em0a_normalActions[e->action](e);
}

// Hit: leaves a break effect with its sound and removes the enemy.
void em0a_damage(Entity *e) {
    Entity *work;

    work = GetSetWork(0xf, 5, 0x40);
    if (work != 0) {
        ObjPosCopy(e, work);
        SoundReqClipped(e, 0x221);
    }
    PutObjWork(e);
}

// Starts em0a: sprite bits, the hitbox and the animation of the first state.
void em0a_init(Entity *e) {
    u32 sprite;

    sprite = e->spriteSettings.draw; // the original reads the sprite bits before it writes the action
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 3;
    e->hitbox = em0a_hitbox;
    e->action = e->action + 1;
    e->timer = 0x40;
    e->subtimer = 0x10;
    e->child = 0;
    if (gameState.themeNo == 3 || gameState.themeNo == 5) {
        e->spriteSettings.basePalette = 5;
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
    InitAnimationForceUpdate(e, 0);
}

// em0a_gatagata: while the object has no child it searches for one in an area that grows by 0x10 every 4 frames.
// The timer bobs the y position through a 4-step table; when it runs out the action advances, the cell under the
// object is rewritten (by type) and a new set object is made at its position.
void em0a_gatagata(Entity *e) {
    if (e->child == NULL) {
        if ((e->timer & 3) == 0) {
            e->subtimer += 0x10;
        }
        Entity *found = FindTargetInRange(e, e->subtimer, e->subtimer);
        if (found != NULL) {
            e->child = found;
        }
    }
    e->timer--;
    e->y.HALF.HI += em0aBobOffsets[e->timer & 3];
    if (e->timer != 0) {
        return;
    }
    e->action += 1;
    e->zVelocity = 0x20000;
    u16 cell;
    switch (e->type) {
    case 0:
        if ((e->layer >> 14) != 2) {
            cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
            RewCell(0x2f, cell, e->layer);
        } else {
            cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
            RewCell(0x58, cell, e->layer);
        }
        break;
    case 1:
        cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
        RewCell(0x158, cell, e->layer);
        break;
    default:
        break;
    }
    {
        s32 slot = 0xf;
        Entity *obj = GetSetWork(slot, 4, 0x40);
        if (obj == NULL) {
            return;
        }
        ObjPosCopy(e, obj);
        SoundReqClipped(e, 0x230 - slot);
    }
}

// Jump: gravity, and when the actor is falling close to the floor it starts the next state with 30 frames.
void em0a_jump(Entity *e) {
    UpdateGravity(e, 0x2800);
    if (e->zVelocity >= 0) {
        return;
    }
    if (e->z.HALF.HI <= -8) {
        return;
    }
    e->action += 1;
    e->timer = 0x1e;
    e->statusFlags |= 0x80;
}

// Wait: counts the timer, then the subtimer with the frame bit; at the end the direction is set and the smoke starts.
void em0a_wait(Entity *e) {
    if (e->timer != 0) {
        e->timer -= 1;
        e->subtimer = 0xc;
        return;
    }
    UpdateAnimationSingleFrame(e);
    e->subtimer -= e->frame & 1;
    if (e->subtimer != 0) {
        return;
    }
    e->action += 1;
    if (e->child != 0) {
        e->direction = GetFacingDirection(e, e->child);
    } else {
        e->direction = Random() & 0x1f;
    }
    KemuriSet(e);
}

// Flies; breaks (effect, sound, removed) on a wall, or when the cell under it is one of two kinds that stop it.
void em0a_move(Entity *e) {
    Entity *work;
    u16 cell;
    u16 kind;

    UpdateAnimationSingleFrame(e);
    ProcessMovement2(e);
    if (e->wallFlags != 0) {
        work = GetSetWork(0xf, 5, 0x40);
        if (work != 0) {
            ObjPosCopy(e, work);
            SoundReqClipped(e, 0x221);
        }
        PutObjWork(e);
        return;
    }
    if ((e->layer & 0x4000) == 0) {
        return;
    }
    s16 posY;
    s16 posX;

    posY = e->y.HALF.HI;
    posX = e->x.HALF.HI;
    cell = (u16)((posX >> 4) | ((posY >> 4) << 6));
    kind = (u16)(GetActTileForCellKind(GetCellKind(cell, e->layer)) + 0x3b8 + 0xfc00);
    if (kind > 1) {
        return;
    }
    work = GetSetWork(0xf, 5, 0x40);
    if (work != 0) {
        ObjPosCopy(e, work);
        SoundReqClipped(e, 0x221);
    }
    PutObjWork(e);
}
