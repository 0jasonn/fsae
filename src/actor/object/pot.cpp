#include "engine/functions.h"
#include "actor/object/setdisp.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"
#include "engine/irq.h"
#include "engine/display_state.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "actor/object/pot_throw.h"
#include "actor/object/pot_puton.h"
#include "engine/sound/m4a_vsync_api.h"

// Pot actor (module pot): setup, the pot resting on the ground, the throw shared with grass, and the states of a
// carried, thrown and pushed pot and of the pot worn on a player's head.

void grass_throw(Entity *e);
void pot_push(Entity *e);
void pot_puton(Entity *e);
void grass_throw_init(Entity *e);
void Throw_NoOp(Entity *e);
void pot_throw_end(Entity *e);
void throw_delete(Entity *e);
void throw_hold(Entity *e);

static EntityFunc pot_states[] = {pot_init, pot_move, grass_throw, pot_push, pot_puton}; // indexed by e->action
static u8 pot_putonLimit = 30; // subtimer limit of a pot being carried
static u8 pot_hitbox[] = {0, 0, 6, 3, 3, 6, 0, 0}; // hitbox of a pot

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static u8 pot_anim0[] = {0, 255, 0, 0x80, 4, 0};
static u8 pot_anim1[] = {1, 255, 0, 0x80, 4, 0};
static u8 pot_anim2[] = {2, 255, 0, 0x80, 4, 0};
static u8 pot_anim3[] = {3, 255, 0, 0x80, 4, 0};
static u8 pot_anim4[] = {4, 255, 0, 0x80, 4, 0};
static u8 pot_anim5[] = {5, 255, 0, 0x80, 4, 0};
static u8 pot_anim6[] = {6, 255, 0, 0x80, 4, 0};
static u8 pot_anim7[] = {7, 255, 0, 0x80, 4, 0};

static u8 grass_hitbox[] = {0, 0, 6, 3, 3, 6, 3, 3}; // hitbox of a thrown object
u8 *pot_anims[] = {pot_anim0, pot_anim1, pot_anim2, pot_anim3, pot_anim4, pot_anim5, pot_anim6, pot_anim7};

static s8 pot_dirOffsets[] = {0, -16, 16, 0, 0, 16, -16, 0}; // (dx, dy) of the four directions
// The throw (action 2 of pot_states), indexed by e->subAction
static EntityFunc grass_throw_states[] = {
    grass_throw_init, Throw_NoOp, pot_throw_throw, pot_throw_end, throw_delete, throw_hold, throw_holdoff,
};

// Runs the handler of the current action (pot_states).
void Pot(Entity *e) {
    pot_states[e->action](e);
}

// pot_init, 0x0205e9dc: sets up the pot (sprite, hitbox, speed, 1 pixel up), remembers the BG cell and state byte
// under it (a 0x4002 cell removes the pot) and marks the cell as occupied (0x4002, state 0x1d).
void pot_init(Entity *e) {
    BG_BUFF_ *bg;
    e->action++;
    e->hitbox = pot_hitbox;
    e->speed = 0x80;
    e->y.HALF.HI -= 1;
    e->carryFlags = 0;
    e->spriteIndex = 0xb;
    e->spriteSettings.draw = 1;
    e->spriteSettings.tileHi = 3;
    e->tileLo = 0xf0;
    InitAnimationForceUpdate(e, 5);
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    VARS(Vars_Pot, e)->savedCell = bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    if (VARS(Vars_Pot, e)->savedCell == 0x4002) {
        PutObjWork(e);
        return;
    }
    VARS(Vars_Pot, e)->savedCellState = bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x4002;
    bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x1d;
    ResolveCollisionLayer(e);
}

// Resting pot: while its cell holds the pot mark (0x4002) it can be picked up. On a conveyor cell (0x4003 to 0x4006)
// with a free cell ahead it puts the old cell back and slides off (pot_push). Any other cell breaks it, passing on the
// player of a cell 0x401a to 0x401d.
void pot_move(Entity *e) {
    BG_BUFF_ *bg;
    u16 kind;
    int dir;
    int index;

    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    kind = GetCellKindAtEntity(e);
    if (kind != 0x4002) {
        switch (kind) {
        case 0x4003:
        case 0x4004:
        case 0x4005:
        case 0x4006:
            e->direction = (kind - 0x4003) * 8;
            index = e->direction >> 2;
            if (CheckPointBlocked(e, pot_moveCheckTable, e->x.HALF.HI + pot_dirOffsets[index],
                              e->y.HALF.HI + pot_dirOffsets[index + 1]) == 0) {
                bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCell;
                bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCellState;
                e->timer = 0x20;
                e->action = 3;
                EnqueueSFX(0x22c);
                return;
            }
            bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x4002;
            return;
        default:
            if (GetActTileAtEntity(e) == 0x43) {
                EffectSet(e, 0, 0);
                return;
            }
            bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCell;
            bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCellState;
            pot_clash(e, (kind >= 0x401a && kind <= 0x401d) ? playerWork[kind - 0x401a].entity : NULL);
            return;
        }
    } else {
        RegisterCarryEntity(e);
    }
}

// Thrown object: runs the handler of the current subaction.
void grass_throw(Entity *e) {
    grass_throw_states[e->subAction](e);
}

// First step of the throw: sets the hit data of the thrown object and writes the cell saved at the lift (savedCell,
// savedCellState) back to the map.
void grass_throw_init(Entity *e) {
    Vars_Pot *v = VARS(Vars_Pot, e);
    BG_BUFF_ *bg;
    int cell;

    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    e->hitbox = grass_hitbox;
    e->statusFlags = 0x89;
    e->hitType = 1;
    e->collisionMask = playerWork[e->type2].entity->collisionMask & 0x55;
    cell = MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI);
    bg->screen[cell] = v->savedCell;
    cell = MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI);
    bg->attr[cell] = v->savedCellState;
    e->subAction = e->subAction + 1;
}

// Empty throw subaction: nothing to do while the object is held.
void Throw_NoOp(Entity *e) {
}

// The worn pot on this console, first time only: hides BG layers 1 to 3 and the other objects, removes the shadows and
// turns the music down, saving the old values for pot_remove.
void pot_ware(Entity *e) {
    if (e->unk_6b != 0) {
        return;
    }
    VARS(Vars_Pot, e)->savedDisplayFlags = displayState.displayFlags;
    displayState.displayFlags &= 0xf1ff;
    frameState.unk_04 = 1;
    *(u32 *)&e->spriteSettings |= 0x1000000;
    e->child->groundFxOffsetY = 0;
    e->groundFxOffsetY = 0;
    VARS(Vars_Pot, e)->objSize = m4aMusicGetVolume();
    m4aMusicSetVolume(10, 0x40);
    e->unk_6b = 1;
}

// pot_remove, 0x0205eefc: undoes pot_ware: restores the BG control word and the music volume.
void pot_remove(Entity *e) {
    if (e->unk_6b == 0) {
        return;
    }
    displayState.displayFlags = VARS(Vars_Pot, e)->savedDisplayFlags;
    frameState.unk_04 = 0;
    *(u32 *)&e->spriteSettings &= ~0x1000000;
    m4aMusicSetVolume(10, VARS(Vars_Pot, e)->objSize);
    e->unk_6b = 0;
}

// Pot in flight. In multiplayer, hitting a free player puts it on that player's head (pot_puton); otherwise the shadow
// stays on and the parent's timer is set to 2.
void pot_throw_throw(Entity *e) {
    if (e->contactFlags & 0x80) {
        if (e->contactedEntity->objKind == 1 && playerWork[e->contactedEntity->type].statusFlags == 0 &&
            playerWork[e->contactedEntity->type].heldObject == 0 &&
            playerWork[e->contactedEntity->type].swimState == 0) {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                u8 playerIndex;

                SetCgColor(0, 0);
                playerWork[e->contactedEntity->type].statusFlags |= 4;
                e->child = e->contactedEntity;
                e->child->child = e;
                e->action = 4;
                e->z.WORD = 0;
                e->timer = 5;
                e->subtimer = 0;
                InitAnimationForceUpdate(e, 6);

                playerIndex = localPlayerIndex;
                if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    playerIndex = *Knife_Single_SinglePlay_GetInstance();
                }
                e->unk_6b = 0;
                if (playerIndex == e->child->type) {
                    pot_ware(e);
                }
                PlCancelItems(e->child);
                return;
            }
        }
    }
    e->groundFxOffsetY = 4;
    if (e->parent != NULL) {
        e->parent->timer = 2;
    }
}

// End of the flight: the pot breaks.
void pot_throw_end(Entity *e) {
    pot_clash(e, playerWork[e->type2].entity);
}

// throw_delete (0x0205f0a8): removes the entity.
void throw_delete(Entity *e) {
    PutObjWork(e);
}

// Once the player of the pot no longer holds anything, runs throw_holdoff.
void throw_hold(Entity *e) {
    // PlayerData.heldObject of the player that holds the pot: nonzero means it is still held
    if (playerWork[e->type2].heldObject != 0) {
        return;
    }
    throw_holdoff(e);
}

// throw_holdoff (0x0205f0e0): sets the state to 1 and clears the sub action.
void throw_holdoff(Entity *e) {
    e->action = 1;
    e->subAction = 0;
}

// Sliding pot: moves until timer runs out, then, unless a tile hazard takes it, comes to rest: saves the BG cell and
// state byte under it and puts the pot mark there (0x4002, state 0x1d). Landing on another pot breaks it.
void pot_push(Entity *e) {
    BG_BUFF_ *bg;
    if (e->timer-- != 0) {
        MoveDir(e);
        CheckLayerTransition(e);
        return;
    }
    if (HandleTileHazard(e) != 0) {
        return;
    }
    e->action = 1;
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    VARS(Vars_Pot, e)->savedCell = bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    if (VARS(Vars_Pot, e)->savedCell == 0x4002) {
        pot_clash(e, NULL);
        return;
    }
    VARS(Vars_Pot, e)->savedCellState = bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x4002;
    bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x1d;
    RegisterCarryEntity(e);
}

// Breaks the pot: creates effect 5, with other (the player hit, or NULL) as its parent, and removes the pot.
void pot_clash(Entity *e, Entity *other) {
    Entity *effect = EffectSet(e, 5, 0x80);

    if (effect != NULL) {
        effect->parent = other;
    }
    PutObjWork(e);
}

// The pot on a player's head: button presses of the wearer count subtimer up until it breaks at pot_putonLimit; some
// states of the wearer break it at once. Runs the screen effect on the wearer's console.
void pot_puton(Entity *e) {
    Vars_PotPuton *v = VARS(Vars_PotPuton, e);
    u8 playerIndex;

    e->statusFlags = 0;
    if ((v->heldKeys ^ 0xffff) & playerKeys[e->child->type]) {
        e->subtimer++;
        e->timer = 5;
        if (!m4aSongNumIsPlaying(0x229)) {
            EnqueueSFX(0x229);
        }
    }
    switch (e->child->action) {
    case 2:
    case 3:
    case 6:
    case 0x11:
        e->subtimer = pot_putonLimit;
        break;
    }
    if (!(playerWork[e->child->type].statusFlags & 4)) {
        e->subtimer = pot_putonLimit;
    }
    if (playerWork[e->child->type].statusFlags & 0x4c11) {
        e->subtimer = pot_putonLimit;
    }
    if (playerWork[e->child->type].hitFlags & 0x20) {
        e->subtimer = pot_putonLimit;
    }
    playerIndex = localPlayerIndex;
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        playerIndex = *Knife_Single_SinglePlay_GetInstance();
    }
    if (e->subtimer >= pot_putonLimit) {
        if (e->unk_6b != 0) {
            pot_remove(e);
        }
        playerWork[e->child->type].statusFlags &= ~4;
        pot_clash(e, NULL);
        return;
    }
    if (playerIndex == e->child->type) {
        if (playerWork[e->child->type].paletteBits.pairRole == 0 ||
            (playerWork[e->child->type ^ 1].statusFlags & 4)) {
            pot_ware(e);
            return;
        }
    }
    pot_remove(e);
}
