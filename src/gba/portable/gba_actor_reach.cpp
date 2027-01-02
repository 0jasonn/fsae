#include "engine/functions.h"
#include "engine/objwork.h"
#include "engine/player.h"
#include "engine/player_item.h"
#include "game/afterplayer.h"
#include "game/keyread.h"
#include "game/plcheck_api.h"

// C++ version of a part of src/gba/gba_actor.s for the portable build: what is in front of a player, walls, objects to lift and other
// players. Same behaviour as the assembly, not the same bytes.

#ifdef __MWERKS__
#pragma optimize_for_size on // to fit into the space of the assembly
#endif

#define PLAYER_COUNT 4
#define CARRY_LIST_SIZE 0x80

// Half width and height of the area in front of the player, by facing (up, right, down, left): for objects to grip or lift,
// for players to lift, for players to push with the boots
PlayerReach plCarryReach[] = {{5, 15}, {15, 5}, {5, 15}, {15, 5}};
PlayerReach plCarryPlayerReach[] = {{5, 15}, {15, 5}, {5, 15}, {15, 5}};
PlayerReach plPushPlayerReach[] = {{8, 15}, {15, 8}, {8, 15}, {15, 8}};

// By facing: wallFlags bits of that side (all set: blocked), and the point just beyond it, which nothing reads any more
PlayerFacingWall plFacingWallTable[] = {{0x0006, -5, 0}, {0x6000, 0, 7}, {0x0060, 8, 0}, {0x0600, 0, -7}};

// TRUE when the side the player faces is blocked in its whole width. The original also works out the point just beyond the wall from
// the table and returns it in r1 and r2, but no caller uses it.
BOOL PlCheckFacingWall(PlayerData *player) {
    Entity *e = player->entity;
    int mask = plFacingWallTable[facingOf(e)].wallFlags;

    return (e->wallFlags & mask) == mask;
}

// Not 0 when the player walks against a wall: it is blocked in front and the key of that direction is held. Used by the motions of
// walking and pushing. (The original returns the facing + 1 in r3, its callers only test for 0.)
int PlIsPushingWall(Entity *e, PlayerData *player) {
    return PlCheckFacingWall(player) ? plFacingKeys[facingOf(e)] & keysHeld : 0;
}

// Offers an object to the players for lifting. The list lasts one frame (AfterPlayer empties it).
void RegisterCarryEntity(Entity *e) {
    if (data_0212c4e8 < CARRY_LIST_SIZE) {
        data_0212d100[data_0212c4e8++] = e;
    }
}

// The player can grip the object: it is in front, and the player faces it.
BOOL PlIsObjectInReach(Entity *e, Entity *object) {
    const PlayerReach *reach = &plCarryReach[facingOf(e)];

    return CheckHitboxOverlapFacing(e, object, reach->x, reach->y);
}

// Takes the first offered object in front of the player out of the list, so that no other player gets it. NULL when there is none.
Entity *PlTakeCarryEntity(Entity *e) {
    int count = data_0212c4e8;
    int i;

    for (i = 0; i < count; i++) {
        Entity *object = data_0212d100[i];

        if (object != NULL && PlIsObjectInReach(e, object)) {
            data_0212d100[i] = NULL;
            return object;
        }
    }
    return NULL;
}

// The candidate is on the same layer and nothing protects it. Players of the single-player pair and bound ones count even while they
// flash.
static BOOL canTouchPlayer(const Entity *e, const Entity *candidate, BOOL isPaired, BOOL isBound) {
    return candidate->action == 1 && (isPaired || isBound || candidate->iframes == 0) && (e->layer & candidate->layer) >> 14 != 0;
}

// TRUE when the candidate stands in front of the player and can be touched. mine is the PlayerData of e.
static BOOL isPlayerInFront(Entity *e, const PlayerData *mine, const PlayerData *other, int reachX, int reachY) {
    Entity *candidate = other->entity;
    BOOL isBound = other->paletteBits.bind & 1;
    BOOL isPaired = other->paletteBits.pairRole & 1;

    if (candidate == NULL || candidate == e || candidate->z.WORD != 0 || (other->statusFlags & 0x1291) ||
        (other->jumpStatus | other->heldObject | other->swimState) != 0 ||
        (!isBound && (other->bindFlags | other->interactBlocked) != 0) ||
        (isPaired && mine->hitFlags == 0) || // only the boots get hold of a player of the single-player pair
        (candidate->action != 0xb && !canTouchPlayer(e, candidate, isPaired, isBound))) { // 0xb, carried: no further conditions
        return FALSE;
    }
    return CheckOverlapFacing(e, candidate, reachX, reachY);
}

// Number of the next player in front of e, going down from playerNo; -1 when there is none. reachX and reachY are half sizes of the area.
int PlFindNextPlayerInFront(Entity *e, int reachX, int reachY, int playerNo) {
    do {
        if (isPlayerInFront(e, playerOf(e), playerWorkPtrs[playerNo], reachX, reachY)) {
            return playerNo;
        }
    } while (--playerNo >= 0);
    return -1;
}

// The same, starting with the last player.
int PlFindPlayerInFront(Entity *e, int reachX, int reachY) {
    return PlFindNextPlayerInFront(e, reachX, reachY, PLAYER_COUNT - 1);
}

static PlayerData *findPlayer(Entity *e, const PlayerReach *reachByFacing) {
    const PlayerReach *reach = &reachByFacing[facingOf(e)];
    int playerNo = PlFindPlayerInFront(e, reach->x, reach->y);

    return playerNo < 0 ? NULL : playerWorkPtrs[playerNo];
}

// Player in front that can be lifted, or NULL.
Entity *PlFindPlayerToLift(Entity *e) {
    PlayerData *other = findPlayer(e, plCarryPlayerReach);

    return other != NULL && PlCheckMochiage(e, other->entity) ? other->entity : NULL;
}

// Player in front that is pushed along by the boots, or NULL. Not the partner of the single-player mode; the search does not go on
// behind it. The PlayerData is that of the entity's type, like in the original.
Entity *PlFindPlayerToPush(Entity *e) {
    PlayerData *other = findPlayer(e, plPushPlayerReach);

    return other != NULL && !playerOf(other->entity)->paletteBits.partner ? other->entity : NULL;
}

// Object with objId 4 in front of the player that can be lifted, or NULL. It rests (action 1), and is not one that is tied down.
Entity *PlFindObjectToLift(PlayerData *player) {
    Entity *e = player->entity;
    Entity *object;

    for (object = SearchWork(4, 2); object != NULL; object = SearchWorkNext(object, 2)) {
        const PlayerReach *reach = &plCarryReach[facingOf(e)];

        if (object->action == 1 && *(u16 *)object->unk_64 == 0 && object->carryFlags != 6 &&
            CheckEntityOverlap(e, object, reach->x, reach->y)) {
            return object;
        }
    }
    return NULL;
}

// Not 0 when the player cannot lift now: it jumps, or its state does not allow it.
int PlIsLiftBlocked(PlayerData *player) {
    return player->jumpStatus | (player->statusFlags & 0x1201);
}
