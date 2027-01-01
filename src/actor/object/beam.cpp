#include "engine/functions.h"
#include "engine/obj_list.h"
#include "engine/player.h"
#include "actor/object/beam.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "types.h"
#include "engine/map_state.h"
#include "actor/object/setdisp.h"
#include "game/player.h"

// Sword beam (module beam): the beam a player shoots at full health: main update, setup and flight.

static EntityFunc beam_stateTable[] = {beam_init, beam_move}; // by e->action
static u8 beam_hitbox[] = {0, 0, 4, 0, 0, 0, 6, 6};

// Beam main: runs the state handler of the beam unless objects are frozen, then the common object update.
void Beam(Entity *e) {
    if (objActionsFrozen == 0) {
        beam_stateTable[e->action](e);
    }
    DrawEntity(e);
}

// Beam init: copies the owner's position, layer and facing, sets the beam's stats, hitbox and animation, then moves it
// once with beam_move.
void beam_init(Entity *e) {
    Entity *owner;
    u16 layer;

    owner = playerWork[e->type].entity;
    ObjPosCopy(owner, e);
    e->spriteSettings.draw = 1;
    e->attackKnockback = 0xc;
    e->statusFlags = owner->statusFlags + 1;
    e->collisionMask = owner->collisionMask;
    e->hitbox = beam_hitbox;
    e->hurtType = 0x23;
    e->hitType = 0x46;
    e->action++;
    e->speed = 0x380;
    e->tileLo = 0;
    e->spriteSettings.tileHi = 3;
    e->spriteSettings.palette = 1;
    layer = e->layer;
    e->spriteIndex = 0x7f;
    if ((layer & 0xc000) == 0x8000) {
        e->type2 = 1;
    }
    e->animationState = owner->animationState;
    e->direction = owner->animationState << 2;
    e->attackDamage = 4;
    VARS(BeamVars, e)->lifetime = 0x3c;
    InitAnimationForceUpdate(e, (e->animationState >> 1) + 0xc);
    AddCheckSlot(e);
    MoveDir(e);
    EnqueueSFX(0x45);
    beam_move(e);
}

// Beam move: counts the lifetime down, moves, and removes the beam when it hits a wall, a target or the time runs out.
void beam_move(Entity *e) {
    s32 lifetimeBefore;
    BG_BUFF_ *bg;
    s32 cell;
    u16 flags;
    u16 index;
    u16 value;

    lifetimeBefore = VARS(BeamVars, e)->lifetime;
    VARS(BeamVars, e)->lifetime = lifetimeBefore - 1;
    if (lifetimeBefore != 0) {
        UpdateAnimationSingleFrame(e);
        MoveDir(e);
        e->timer++;
        if (e->type2 == 0) {
            UpdateProjectileLayer(e);
        }
        PlWeaponFireCheck(e);

        bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
        cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
        flags = bg->screen[cell];
        index = (u16)(flags & 0x7ff);
        value = bg->cellMap[index];
        if (LookupPairValue(value, projectilePassCells) == 0) {
            if (GetActTileAtEntity(e) != 0x47) {
                if (CheckPointBlocked(e, projectileMoveCheckTable, e->x.HALF.HI, e->y.HALF.HI) != 0) {
                    RemoveCheckSlot(e);
                    EffectSet(e, 0x19, 0);
                    PutObjWork(e);
                }
            }
        }
        if (e->contactFlags != 0) {
            RemoveCheckSlot(e);
            EffectSet(e, 0x19, 0);
            PutObjWork(e);
        }
        if (CheckHitCellAtEntity(e, 0xc) != 0) {
            RemoveCheckSlot(e);
            PutObjWork(e);
        }
    } else {
        RemoveCheckSlot(e);
        PutObjWork(e);
    }
}
