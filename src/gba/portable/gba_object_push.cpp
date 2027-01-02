#ifdef __MWERKS__
#pragma optimize_for_size on // it has to fit into the space of the assembly
#endif
#include "engine/functions.h"
#include "engine/interact_list.h"
#include "engine/player.h"
#include "engine/player_functions.h"

// C++ version of the pushing part of src/gba/gba_object.s for the portable build: objects that push players out of their hitbox,
// and the list of objects for the A button. Same behaviour as the assembly, not the same bytes. UpdateWallFlagsFlying is in
// gba_enemy_move.cpp, next to its only caller.

static inline const Hitbox *hitboxOf(const Entity *e) {
    return (const Hitbox *)e->hitbox;
}

// Players that can be moved

#define STATUS_NOT_MOVABLE 0x1a51 // PlayerData.statusFlags
#define KEYS_12 0x1000            // bit of playerKeysPrev, several enemies do not take a player with it as target

// Actions of the players (plActionTable)
#define ACTION_CARRIED 2
#define ACTION_HOLE 3
#define ACTION_PUSH_BLOCK 5
#define ACTION_SLOPE_EXIT 0xb
#define ACTION_PULL_BLOCK 0x10

static BOOL isFree(const Entity *e) {
    const PlayerData *player = playerOf(e);

    return !(player->statusFlags & STATUS_NOT_MOVABLE) && player->callState == 0 && e->action != ACTION_SLOPE_EXIT &&
           e->action != ACTION_HOLE;
}

// 1 when other objects may move the player. With key bit 12 only the partner of the single-player mode can be moved. Used by floors,
// wells, PushOutPlayers and em29.
int PlCanBeMoved(Entity *e) {
    return isFree(e) && (!(playerKeysPrev[e->type] & KEYS_12) || playerOf(e)->paletteBits.partner);
}

// 1 when a moving platform takes the player with it (plmove). Takes NULL. Not for a player who holds on to the map or has key bit 12,
// not even the partner.
int PlCanRidePlatform(Entity *e) {
    return e != NULL && isFree(e) && playerOf(e)->heldObject != 1 && !(playerKeysPrev[e->type] & KEYS_12);
}

// Pushing

#define MAX_PUSH 4 // pixels per frame

static inline int distance(int d) {
    return d < 0 ? -d : d;
}

// When the hitboxes of e and target overlap, moves target out of e along the axis with the smaller overlap, up or down only when it is
// really smaller. Returns 1 when target was moved (or a wall stopped it), 0 also when they only touch.
int PushOutEntity(Entity *e, Entity *target) {
    const Hitbox *box = hitboxOf(e);
    const Hitbox *targetBox = hitboxOf(target);
    int dx = (u16)target->x.HALF.HI + targetBox->offsetX - (u16)e->x.HALF.HI - box->offsetX;
    int dy = (u16)target->y.HALF.HI + targetBox->offsetY - (u16)e->y.HALF.HI - box->offsetY;
    int overlapX = box->halfWidth + targetBox->halfWidth - distance(dx);
    int overlapY = box->halfHeight + targetBox->halfHeight - distance(dy);
    int overlap;
    u8 direction;

    if (overlapX <= 0 || overlapY <= 0) {
        return 0;
    }
    if (overlapY < overlapX) {
        overlap = overlapY;
        direction = dy < 0 ? 0 : 0x10;
    } else {
        overlap = overlapX;
        direction = dx < 0 ? 0x18 : 8;
    }
    LinearMoveDirection(target, (overlap > MAX_PUSH ? MAX_PUSH : overlap) << 8, direction);
    return 1;
}

static BOOL canBePushed(Entity *player) {
    return PlCanBeMoved(player) || playerOf(player)->paletteBits.bind != 0;
}

static BOOL canBePushedStrict(Entity *player) {
    if (player->action == ACTION_PUSH_BLOCK || player->action == ACTION_PULL_BLOCK) {
        return FALSE;
    }
    if (playerOf(player)->heldObject == 2 && player->frame != 0) {
        return FALSE;
    }
    return PlCanBeMoved(player);
}

// Pushes the players out of e and returns a bit for each one that was pushed. Player 0 always exists, the others up to the first one
// that is missing.
static int pushOutPlayers(Entity *e, BOOL (*canPush)(Entity *player)) {
    int pushed = 0;

    for (int i = 0; i < 4; i++) {
        Entity *player = playerWork[i].entity;

        if (i != 0 && player == NULL) {
            break;
        }
        if (canPush(player) && PushOutEntity(e, player)) {
            if (player->action == ACTION_CARRIED) {
                player->subAction = 3;
            }
            pushed |= 1 << i;
        }
    }
    return pushed;
}

// Used by em2c, set07 and set40. Players that are bound are pushed as well. The original also returns the players that were pushed, but
// its prototype has no result and no caller uses it.
void PushOutPlayers(Entity *e) {
    pushOutPlayers(e, canBePushed);
}

// Used by set44, which damages the players that it gets. Leaves out players who push or pull a block or hold on to an object.
int PushOutPlayersStrict(Entity *e) {
    return pushOutPlayers(e, canBePushedStrict);
}

// Objects for the A button

// Puts an object into the list, when there is room. Used by set21, set38 and set41.
void RegisterInteractEntity(Entity *e) {
    e->interactPlayer = 0;
    for (int i = 0; i < INTERACT_COUNT; i++) {
        if (plScratchBuffer[i] == NULL) {
            plScratchBuffer[i] = e;
            return;
        }
    }
}

// Takes an object out of the list and closes the gap. Used by set38 when its object is taken.
void UnregisterInteractEntity(Entity *e) {
    int kept = 0;

    for (int i = 0; i < INTERACT_COUNT; i++) {
        if (plScratchBuffer[i] != e) {
            plScratchBuffer[kept++] = plScratchBuffer[i];
        }
    }
    while (kept < INTERACT_COUNT) {
        plScratchBuffer[kept++] = NULL;
    }
}
