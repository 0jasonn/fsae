#include "engine/functions.h"
#include "engine/objwork.h"
#include "engine/player.h"
#include "engine/player_item.h"

// C++ version of the end of src/gba/gba_actor.s for the portable build: dashing with the boots, which pushes another player along.
// Same behaviour as the assembly, not the same bytes.

#ifdef __MWERKS__
#pragma optimize_for_size on // to fit into the space of the assembly
#endif

// PlayerData.hitFlags
#define BOOTS_SLOPE 0x10   // dashing up a slope
#define BOOTS_PUSHED 0x20  // this player is pushed along
#define BOOTS_DASH 0x40
#define BOOTS_PUSHING 0x80 // this player pushes another one

#define MAGNET_PULLED 0x80

#define STATE_BONK 6
#define STATE_SLOPE_DASH 7

static inline PlayerVars *varsOf(Entity *e) {
    return VARS(PlayerVars, e);
}

// The pushed player still stands in front and can be pushed.
static BOOL isStillPushed(Entity *e, const PlayerData *other) {
    const PlayerReach *reach = &plPushPlayerReach[facingOf(e)];

    return other->entity->action == 1 && other->swimState == 0 && CheckOverlapFacing(e, other->entity, reach->x, reach->y);
}

// Keeps the pushed player 16 pixels ahead. When it runs into a wall, this player stops.
static void pushPlayer(Entity *e, Entity *other) {
    int distance, room;

    if (e->animationState & 2) {
        distance = (u16)e->x.HALF.HI - (u16)other->x.HALF.HI;
    } else {
        distance = (u16)e->y.HALF.HI - (u16)other->y.HALF.HI;
    }
    if (distance < 0) {
        distance = -distance;
    }
    room = 16 - distance;
    if (room < 0) {
        return;
    }
    if (room > 8) {
        room = 8;
    }
    other->speed = room << 7; // half the way in each of the two steps
    other->direction = e->direction;
    PlMoveStep(other);
    PlMoveStep(other);
    if (other->wallFlags & wallMasksByDirection[other->direction]) {
        e->speed = 0;
    }
}

// Starts to push a player that stands in the way.
static void findPlayerToPush(Entity *e, PlayerData *player) {
    Entity *other, *effect;
    PlayerData *otherPlayer;

    if (player->magnetFlags & MAGNET_PULLED) {
        return;
    }
    other = PlFindPlayerToPush(e);
    if (other == NULL) {
        return;
    }
    PlCancelItems(other);
    varsOf(other)->pusher = player;
    other->animationState = e->animationState;
    otherPlayer = playerOf(other);
    otherPlayer->hitFlags = BOOTS_DASH | BOOTS_PUSHED;
    varsOf(e)->pushed = otherPlayer;
    effect = GetObjWork();
    if (effect != NULL) {
        RegistObjWork(2, effect);
        effect->objId = 8;
        effect->objKind = 8;
        effect->flags = 0x80;
        effect->parent = otherPlayer->entity;
        effect->type = otherPlayer->entity->type;
        effect->type2 = 0;
        effect->action = 0;
        effect->subAction = 0;
    }
    player->hitFlags |= BOOTS_PUSHING;
}

// The dash has reached a slope that goes up in the direction of the player.
static BOOL isAtSlope(Entity *e) {
    int facing = facingOf(e);
    const s8 *offset = plBootsProbeOffsets[facing];
    int tile = GetActTileRelativeToEntity(e, offset[0], offset[1]);
    const u16 *slope = FindPair(tile, plSlopeTiles);

    return slope != NULL && slope[1] - 1 == facing;
}

// One frame of the dash with the boots, for the dashing player and for the one that is pushed along. Used by the normal action and by the
// dash on a slope. TRUE: the dash on a slope has started and run, the action that called this has to return.
BOOL PlUpdateBootsDash(Entity *e) {
    PlayerData *player = playerOf(e);

    if (!(player->hitFlags & BOOTS_DASH)) {
        return FALSE;
    }
    if (player->hitFlags & BOOTS_PUSHED) {
        player->inputDirection = facingOf(e) << 3;
        e->direction = player->inputDirection;
    }

    if ((player->hitFlags & BOOTS_PUSHING) && isStillPushed(e, varsOf(e)->pushed)) {
        pushPlayer(e, varsOf(e)->pushed->entity);
    } else {
        if (player->hitFlags & BOOTS_PUSHING) {
            varsOf(e)->pushed->hitFlags = 0;
            player->hitFlags &= ~BOOTS_PUSHING;
        }
        findPlayerToPush(e, player);
    }

    if (player->hitFlags & BOOTS_PUSHING) {
        int otherFlags = varsOf(e)->pushed->hitFlags;

        if (!(otherFlags & BOOTS_PUSHED)) {
            player->hitFlags &= ~BOOTS_PUSHING;
        }
        if (otherFlags & BOOTS_SLOPE) {
            e->speed = 0x100;
        }
    }
    if (player->hitFlags & BOOTS_SLOPE) {
        return FALSE;
    }

    UpdateAnimationLoadGfx(e, e->spriteIndex);
    if (isAtSlope(e)) {
        player->hitFlags |= BOOTS_SLOPE;
        player->statusFlags |= 1;
        PlRunNewState(e, player, STATE_SLOPE_DASH);
        return TRUE;
    }

    if (player->hitFlags & BOOTS_PUSHED) {
        int mask = wallMasksByDirection[player->inputDirection];

        if ((e->wallFlags & mask) == mask) { // pushed against a wall
            e->action = STATE_BONK;
            e->subAction = 0;
            player->stateTimer = 0;
            player->hitFlags = 0;
            player->inputDirection = 0xff;
        } else {
            e->speed = 0; // the other player does the moving
            if (varsOf(e)->pusher->hitFlags == 0) {
                player->hitFlags = 0;
            }
        }
    }
    return FALSE;
}
