#include "actor/object/shield.h"
#include "actor/object/yuka.h"
#include "engine/entity.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "game/check.h"

// C++ version of the end of src/gba/gba_cell.s for the portable build: the slots of the collision check and the players on a moving
// floor. Same behaviour as the assembly, not the same bytes.

#define CHECK_SLOT_COUNT 16

// Adds the object to the ring of collision slots, in front of the list head, which makes it the last one. Returns its slot, NULL when
// all are in use. The ring is never empty: CheckPlsSet starts it with player 0.
static CheckSlot *linkSlot(Entity *e) {
    int i;

    for (i = 0; i < CHECK_SLOT_COUNT; i++) {
        CheckSlot *slot = &checkSlots[i];

        if (slot->entity == NULL) {
            CheckSlot *head = checkListHead;
            CheckSlot *last = head->prev;

            slot->prev = last;
            slot->next = head;
            head->prev = slot;
            last->next = slot;
            slot->entity = e;
            e->drawFlags.inCheckList = 1;
            return slot;
        }
    }
    return NULL;
}

// Lets an object look for others in the collision check. Used by weapons, shots and CheckPlsSet.
void AddCheckSlot(Entity *e) {
    linkSlot(e);
}

// The same, but the object becomes the head of the list, so its hits are tested first. Used by shieldMove for a raised shield.
void AddCheckSlotFirst(Entity *e) {
    CheckSlot *slot = linkSlot(e);

    if (slot != NULL) {
        checkListHead = slot;
        slot->isFirst = 1;
    }
}

// Takes an object out of the collision check; does nothing when it has no slot. The list head only moves on when the slot was added
// with AddCheckSlotFirst and the one before it was not. The assembly needs e again afterwards (RemoveCheckSlot_asm in the bridge).
void RemoveCheckSlot(Entity *e) {
    int i;

    for (i = 0; i < CHECK_SLOT_COUNT; i++) {
        CheckSlot *slot = &checkSlots[i];

        if (slot->entity == e && e->drawFlags.inCheckList) {
            CheckSlot *prev = slot->prev;
            CheckSlot *next = slot->next;
            u8 wasFirst = slot->isFirst;

            slot->entity = NULL;
            slot->count = 0;
            slot->isFirst = 0;
            prev->next = next;
            next->prev = prev;
            if (wasFirst == 1 && prev->isFirst != 1) {
                checkListHead = next;
            }
            e->drawFlags.inCheckList = 0;
            return;
        }
    }
}

// Players on a moving floor

#define PL_STATUS_SMALL 0x80      // PlayerData.statusFlags: shrunk (PlKobito)
#define PL_STATUS_NO_FLOOR 0x1051 // a moving floor does not carry the player; 0x1000: on a boat
#define PL_MOTION_SHRINK 0x1ac    // motion while the player shrinks, always carried
#define PL_JUMP_ATTACK 0x20       // PlayerData.jumpStatus: jump attack
#define PL_ACTION_HOLE 3          // Entity.action of a player: falls into a hole (PlHole)
#define BIND_HELD 1               // PlayerData.paletteBits.bind, bit 0

#define LAYER_GROUP 0xc000 // the bits of Entity.layer that CheckEntityTouch compares

// TRUE when a distance is from -reach to reach - 1
static inline BOOL isInside(s32 distance, u32 reach) {
    return (u32)(distance + reach) < reach * 2;
}

// TRUE when the player stands on the floor e.
static inline BOOL isOnFloor(const Entity *e, const Hitbox *box, const PlayerData *work, const Entity *player) {
    if (work->motionId != PL_MOTION_SHRINK && (work->statusFlags & PL_STATUS_NO_FLOOR)) {
        return FALSE;
    }
    if (player->action == PL_ACTION_HOLE) {
        return FALSE;
    }
    if (!isInside((u16)player->x.HALF.HI - (u16)e->x.HALF.HI, box->halfWidth) ||
        !isInside((u16)player->y.HALF.HI + 3 - (u16)e->y.HALF.HI, box->halfHeight)) { // the feet
        return FALSE;
    }
    if (!(work->paletteBits.bind & BIND_HELD) && !(work->jumpStatus & PL_JUMP_ATTACK) && player->z.HALF.HI < -5) {
        return FALSE; // in the air
    }
    return ((e->layer & player->layer) >> 14) != 0 && work->floorIgnoreTimer == 0;
}

// Marks the players that stand on a moving floor in yukaFlags, moves them to its layer and lets the map floor below have no effect
// on them this frame. small: only shrunk players.
static void carryPlayers(Entity *e, BOOL small) {
    const Hitbox *box = (const Hitbox *)e->hitbox;
    int i;

    for (i = 0; i < 4; i++) {
        PlayerData *work = &playerWork[i];
        Entity *player = work->entity;

        if (player == NULL || (small && !(work->statusFlags & PL_STATUS_SMALL)) || !isOnFloor(e, box, work, player)) {
            continue;
        }
        work->floorIgnoreTimer = 1;
        VARS(Vars_Yuka, e)->yukaFlags |= 1 << i;
        player->layer = (e->layer & LAYER_GROUP) | (player->layer & ~LAYER_GROUP);
        UpdateSpriteForCollisionLayer(player);
    }
}

// The players on the floor e. Used by yukaCheck and set16_move.
void CheckPlayersOnFloor(Entity *e) {
    carryPlayers(e, FALSE);
}

// The same for shrunk players only. Used by set16_move for the types from 9 on.
void CheckSmallPlayersOnFloor(Entity *e) {
    carryPlayers(e, TRUE);
}
