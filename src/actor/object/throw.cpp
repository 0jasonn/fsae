#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/tama11.h"
#include "game/bganm_api.h"
#include "actor/object/throw_throw.h"
#include "engine/map_state.h"
#include "actor/object/setdisp.h"

// Actor Throw: an object a player lifts and throws (set up by tama11_throw_init, flown by throw_throw_080560).

void throw_throw_080560(Entity *e);

static const u8 tama11_throwHitbox[] = {0, 0, 4, 0, 0, 4, 4, 4};
static const s32 tama11_speedTable[] = {576, 512, 512}; // Flight speed, indexed by carryFlags >> 4
// Indexed by e->subAction
static const EntityFunc Throw_stateTable[] = {
    tama11_throw_init, throw_move, throw_throw_080560, tama11_putObjWorkThunk,
};
// Per subtimer: animation, tileLo, palette, unused
static const u8 tama11_throwParams[][4] = {{0, 0xe8, 2, 0}, {0, 0xe0, 5, 0}};
static const s32 tama11_zVelTable[] = {81920, 32768, 81920}; // Start z velocity, indexed by carryFlags >> 4
static const s8 throw_probeOffsets[] = {0, -6, 6, 0, 0, 6, -6, 0}; // (dx, dy) of the cell in front, per direction / 4

// Throw: dispatches on subAction through Throw_stateTable unless the game is paused, then runs DrawEntity.
void Throw(Entity *e) {
    if (objActionsFrozen == 0) {
        Throw_stateTable[e->subAction](e);
    }
    DrawEntity(e);
}

// tama11_throw_init (0x02080320): sets up a thrown object. With a linked entity it copies that entity's position,
// otherwise it initialises itself and links to itself, then mirrors the throw's size bits and lifts the player.
void tama11_throw_init(Entity *e) {
    Entity *owner;
    Entity *linked;
    const u8 *params;
    u8 index;

    owner = playerWork[e->type].entity;
    linked = e->child;
    e->subAction++;
    e->hitbox = tama11_throwHitbox;
    if (linked != NULL) {
        e->x.WORD = linked->x.WORD;
        e->y.WORD = linked->y.WORD;
        e->z.WORD = linked->z.WORD;
        e->carryFlags = linked->carryFlags;
        linked->spriteSettings.drawList = owner->spriteSettings.drawList;
    } else {
        index = e->subtimer;
        params = tama11_throwParams[0];
        linked = e;
        e->child = e;
        e->action = 2;
        e->tileLo = params[index * 4 + 1];
        e->spriteSettings.palette = params[index * 4 + 2];
        e->spriteIndex = 0xb;
        e->spriteSettings.draw = 1;
        e->spriteSettings.tileHi = 3;
        InitAnimationForceUpdate(e, params[index * 4]);
        if (gameState.themeNo == 3 && e->subtimer == 0) {
            e->spriteSettings.basePalette = 5;
            e->spriteSettings.palette = e->spriteSettings.basePalette;
        }
        e->carryFlags = 0;
        e->spriteSettings.drawList = owner->spriteSettings.drawList;
        PlLiftSync(owner);
    }
    VARS(Tama11Vars, e)->copiedKind = linked->objKind;
    VARS(Tama11Vars, e)->copiedId = linked->objId;
}

// throw_move (0x02080494): while the child keeps the object kind and id that throw_init copied and has reached action 2,
// waits for the player (special state, flag at 0x71 of the player's object clear) and then starts the throw with
// throwinit. If the child changed or is not in action 2, the object is removed.
void throw_move(Entity *e) {
    Entity *child;
    Entity *player;
    u8 type;

    child = e->child;
    type = e->type;
    player = playerWork[type].entity;
    if (VARS(Tama11Vars, e)->copiedKind == child->objKind || VARS(Tama11Vars, e)->copiedId == child->objId) {
        if (child->action != 2) {
            PlClearHeldObject(&playerWork[type]);
            PutObjWork(e);
            return;
        }
        if (playerWork[type].heldObject != 0 && player->unk_6c[5] == 0) {
            return;
        }
        throwinit(e);
        e->subAction++;
        e->direction = 0xff;
        e->zVelocity = 0;
        return;
    }
    PlClearHeldObject(&playerWork[type]);
    PutObjWork(e);
}

// throw_throw (0x02080560, symbol throw_throw_080560): the Throw actor carrying its child (the thrown object) through
// the air. While it flies it moves, follows the cell walls and falls; on landing it breaks, bounces or stops; while
// it has no speed yet it waits for the player to let go.
void throw_throw_080560(Entity *e) {
    Entity *owner;
    Entity *thrown;
    Entity *spawned;
    int kind;
    u16 cell;

    thrown = e->child;
    owner = playerWork[e->type].entity;
    if (thrown->action != 2) {
        RemoveCheckSlot(e);
        PutObjWork(e);
        return;
    }
    if (e->contactFlags & 0x80) {
        e->direction = 0xff;
    }
    if (e->speed != 0) {
        if (e->knockbackDuration & 0x80) {
            e->knockbackDuration = 0;
            e->direction = e->knockbackDirection;
        }
        if (thrown->objKind == 1 || thrown->objKind == 3) {
            LinearMoveUpdate(e);
            if (thrown->objKind == 1) {
                if (GetActTileRelativeToEntity(e, throw_probeOffsets[e->direction >> 2], throw_probeOffsets[(e->direction >> 2) + 1]) == 0x2d) {
                    e->direction = 0xff;
                }
                if (GetActTileRelativeToEntity(thrown, 0, 0) == 6) {
                    spawned = GetSetWork(0x39, 0, 0);
                    if (spawned != NULL) {
                        cell = (thrown->x.HALF.HI >> 4) | ((thrown->y.HALF.HI >> 4) << 6);
                        spawned->x.HALF.HI = ((cell & 0x3f) << 4) | 8;
                        spawned->y.HALF.HI = ((cell & 0xfc0) >> 2) | 8;
                        spawned->layer = thrown->layer;
                    }
                }
            }
        } else if (GetActTileRelativeToEntity(e, throw_probeOffsets[e->direction >> 2], throw_probeOffsets[(e->direction >> 2) + 1]) == 0x47) {
            MoveDir(e);
        } else if (!Check1BlockOshiYoyaku((e->x.HALF.HI >> 4) | (((e->y.HALF.HI + 6) >> 4) << 6), e->layer)) {
            kind = GetCollisionDataAtEntity(e);
            if (kind != 0x24 && kind != 0x26) {
                LinearMoveUpdate(e);
            }
        }
        if (UpdateGravity(e, 0x2000) == 0) {
            thrown->zVelocity = e->zVelocity;
            thrown->x.WORD = e->x.WORD;
            thrown->y.WORD = e->y.WORD;
            thrown->z.WORD = e->z.WORD;
            kind = GetCollisionDataRelativeToEntity(e, 0, 3);
            switch (kind) {
            case 0x20:
            case 0x21:
            case 0x24:
            case 0x25:
                if (thrown->objKind != 1) {
                    e->y.HALF.HI += 3;
                    switch (kind) {
                    case 0x21:
                        EffectSet(e, 0, 0);
                        break;
                    case 0x25:
                        EffectSet(e, 0xc, 0);
                        break;
                    case 0x20:
                    case 0x24:
                        EffectSet(e, 0xb, 0);
                        break;
                    }
                    thrown->subAction = 4;
                } else {
                    thrown->subAction = 3;
                }
                RemoveCheckSlot(e);
                PutObjWork(e);
                break;
            default:
                if (e->child == e) {
                    if (e->type2 != 0) {
                        if (e->type2 == 0xf) {
                            EffectSet(e, e->timer, 0x80);
                        } else {
                            spawned = GetObjWork();
                            if (spawned != NULL) {
                                spawned->objId = e->type2;
                                spawned->objKind = 6;
                                spawned->type = e->timer;
                                spawned->x.WORD = e->x.WORD;
                                spawned->y.WORD = e->y.WORD;
                                spawned->z.WORD = e->z.WORD;
                                RegistObjWork(6, spawned);
                            }
                        }
                    }
                    RemoveCheckSlot(e);
                    PutObjWork(e);
                } else if (e->timer != 0 || (thrown->objKind == 6 && thrown->objId == 5)) {
                    if (e->timer == 1) {
                        SoundReqClipped(owner, 0xa);
                    }
                    thrown->subAction = 3;
                    UpdateSpriteForCollisionLayer(e);
                    thrown->spriteSettings.drawList = e->spriteSettings.drawList;
                    thrown->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
                    RemoveCheckSlot(e);
                    PutObjWork(e);
                } else {
                    SoundReqClipped(owner, 0xa);
                    e->timer++;
                    e->zVelocity = 0x10000;
                    e->speed >>= 1;
                }
                break;
            }
            if (thrown->objKind == 1) {
                cell = GetCellKind(((thrown->x.HALF.HI - mapState.originX) >> 4) |
                                       (((thrown->y.HALF.HI - mapState.originY) >> 4) << 6),
                                   thrown->layer);
                if (GetActTileForCellKind(cell) == 0x43 && cell != playerWork[thrown->type].paletteBits.color + 0x176) {
                    playerWork[thrown->type].unk_32 = 1;
                }
            }
        } else {
            UpdateProjectileLayer(e);
            ObjLiftPrioCheck(e);
            thrown->x.WORD = e->x.WORD;
            thrown->y.WORD = e->y.WORD;
            thrown->z.WORD = e->z.WORD;
            thrown->layer = e->layer;
            thrown->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
            thrown->spriteSettings.drawList = e->spriteSettings.drawList;
            if (thrown->layer & 0x4000) {
                cell = GetCellKind((thrown->x.HALF.HI >> 4) | (((thrown->y.HALF.HI + 0xf) >> 4) << 6), thrown->layer);
                if (GetActTileRelativeToEntity(thrown, 0, 0xf) == 0x4009 || (cell >= 0x109 && cell <= 0x10c)) {
                    thrown->spriteSettings.drawList = thrown->spriteSettings.oamPriority = 2;
                }
            }
            thrown->zVelocity = e->zVelocity;
            thrown->direction = e->direction;
        }
    } else if (owner->frame & 1) {
        SoundReqClipped(playerWork[e->type].entity, 0xc2);
        throwinit(e);
    } else if (playerWork[e->type].heldObject == 0 || VARS(Vars_ThrowOwner, owner)->liftState != 0) {
        throwinit(e);
        e->direction = 0xff;
        e->zVelocity = 0;
    }
}

// Removes the object: a tail call to PutObjWork.
void tama11_putObjWorkThunk(Entity *e) {
    ((void (*)(Entity *))PutObjWork)(e);
}

// throwinit (0x02080b60): starts the flight of a thrown object. If the child still has the kind and id that throw_init
// copied, the object takes the player's pose (sprite bits, position, layer, status flags), the speed and z velocity
// for its direction, the child's hitbox and height, and sets its attack values. Otherwise the object is removed.
void throwinit(Entity *e) {
    Entity *player;
    Entity *other;
    u8 idx;
    Entity *child;

    player = playerWork[e->type].entity;
    idx = e->carryFlags >> 4;
    child = e->child;
    *(u32 *)&player->unk_6c[0] = 0;
    if (VARS(Tama11Vars, e)->copiedKind == child->objKind && VARS(Tama11Vars, e)->copiedId == child->objId) {
        other = e->child;
        if (other != e) {
            other->subAction = 2;
            child = other;
        } else {
            e->groundFxOffsetY = 4;
        }
        e->spriteSettings.drawList = player->spriteSettings.drawList;
        e->spriteSettings.oamPriority = player->spriteSettings.oamPriority;
        e->hitbox = child->hitbox;
        e->speed = tama11_speedTable[idx];
        e->zVelocity = tama11_zVelTable[idx];
        e->z.HALF.HI = child->z.HALF.HI;
        e->y.HALF.HI = player->y.HALF.HI;
        e->x.HALF.HI = player->x.HALF.HI;
        e->layer = player->layer;
        e->attackDamage = 3;
        e->attackKnockback = 0xc;
        e->hurtType = 0x17;
        e->statusFlags = player->statusFlags;
        e->hitType = 1;
        AddCheckSlot(e);
    } else {
        PlClearHeldObject(&playerWork[e->type]);
        PutObjWork(e);
    }
}
