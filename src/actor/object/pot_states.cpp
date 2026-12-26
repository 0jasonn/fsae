#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "engine/irq.h"
#include "engine/display_state.h"
#include "engine/local_player_index.h"
#include "engine/player.h"
#include "actor/object/pot_throw.h"
#include "engine/bg_buff.h"
#include "actor/object/setdisp.h"
#include "actor/object/pot_puton.h"
#include "engine/sound/m4a_vsync_api.h"

// Pot actor states (module pot). Address -> name:
//   0x0205ee78 Throw_NoOp (empty state handler)
//   0x0205ee7c pot_ware
//   0x0205eefc pot_remove
//   0x0205ef50 pot_throw_throw (original name throw_throw)
//   0x0205f084 pot_throw_end (original name throw_end)
//   0x0205f0a8 throw_delete
//   0x0205f0b4 throw_hold
//   0x0205f0e0 throw_holdoff
//   0x0205f0f4 pot_push
//   0x0205f224 pot_clash (original name)
//   0x0205f250 pot_puton (original name)

void Throw_NoOp(Entity *e) {
}

// pot_ware, 0x0205ee7c: the first time (unk_6b clear) the carried pot saves the BG control word, clears its priority
// bits, stops the pot and its carrier, remembers the OBJ size and lowers the music volume.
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
                func_0208919c(e->child);
                return;
            }
        }
    }
    e->groundFxOffsetY = 4;
    if (e->parent != NULL) {
        e->parent->timer = 2;
    }
}

void pot_throw_end(Entity *e) {
    pot_clash(e, playerWork[e->type2].entity);
}

// throw_delete (0x0205f0a8): removes the entity.
void throw_delete(Entity *e) {
    PutObjWork(e);
}

// throw_hold (0x0205f0b4): hold check.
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

// pot_push (0x0205f0f4): a pushed pot slides until its timer runs out. At the end, unless the cell is held, the pot
// settles: it remembers the BG cell and state byte under it (pots hitting a 0x4002 cell break at once) and marks the
// cell as occupied (0x4002, state 0x1d).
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

void pot_clash(Entity *e, Entity *other) {
    Entity *effect = EffectSet(e, 5, 0x80);

    if (effect != NULL) {
        effect->parent = other;
    }
    PutObjWork(e);
}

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
