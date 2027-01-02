#include "actor/object/yuka.h"
#include "engine/entity.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "game/check.h"
#include "game/hit.h"
#include "game/multiplay_main.h"

// C++ version of the second half of src/gba/gba_cell.s for the portable build: the overlap tests of objects, the hit test of a pair
// and the side of a moving floor a player stands on. Same behaviour as the assembly, not the same bytes.

// Bits of Entity.statusFlags
#define STATUS_HAS_Z_SIZE 0x10  // its hitbox has a ninth byte, the half size in z
#define STATUS_HIT_FROM_POS 0x20 // the direction of a hit counts from its position, not from the centre of its hitbox

#define DEFAULT_HALF_Z 5 // half size in z of the other objects

static inline const Hitbox *hitboxOf(const Entity *e) {
    return (const Hitbox *)e->hitbox;
}

// Distances from b to a. Coordinates are unsigned here: the sign of a position does not matter.
static inline s32 distanceX(const Entity *a, const Entity *b) {
    return (u16)a->x.HALF.HI - (u16)b->x.HALF.HI;
}

static inline s32 distanceY(const Entity *a, const Entity *b) {
    return (u16)a->y.HALF.HI - (u16)b->y.HALF.HI;
}

// The same between the centres of the hitboxes
static inline s32 centerDistanceX(const Entity *a, const Entity *b) {
    return distanceX(a, b) + hitboxOf(a)->offsetX - hitboxOf(b)->offsetX;
}

static inline s32 centerDistanceY(const Entity *a, const Entity *b) {
    return distanceY(a, b) + hitboxOf(a)->offsetY - hitboxOf(b)->offsetY;
}

// TRUE when a distance is from -reach to reach
static inline BOOL isWithin(s32 distance, u32 reach) {
    return (u32)(distance + reach) <= reach * 2;
}

static inline u32 halfZ(const Entity *e) {
    return (e->statusFlags & STATUS_HAS_Z_SIZE) ? ((const ZHitbox *)e->hitbox)->halfZ : DEFAULT_HALF_Z;
}

// TRUE when two objects touch in x and z, and in y with this reach.
static BOOL isTouching(const Entity *a, const Entity *b, u32 reachY) {
    return isWithin(centerDistanceX(a, b), hitboxOf(a)->halfWidth + hitboxOf(b)->halfWidth) &&
           isWithin(centerDistanceY(a, b), reachY) && isWithin(a->z.HALF.HI - b->z.HALF.HI, halfZ(a) + halfZ(b));
}

// 1 when the hitboxes of two objects on the same layer overlap in x, y and z. In y it also uses the widths of the hitboxes, not the
// heights like HitTestPair. That looks like a mistake of the original.
int CheckEntityTouch(Entity *e, Entity *other) {
    return ((e->layer & other->layer) >> 14) != 0 && isTouching(e, other, hitboxOf(e)->halfWidth + hitboxOf(other)->halfWidth);
}

// Marks on which side of a moving floor the player stands. Up to 8 pixels from the middle in x only above and below count, farther
// out only left and right, and only up to 8 pixels from the middle in y. yukaCheck calls it for every player on the floor.
void yukaSetPlayerSide(Entity *e, Entity *player) {
    s32 dx = distanceX(e, player);
    s32 dy = distanceY(e, player) - 3; // from the feet
    u32 side = 0;

    if (isWithin(dx, 8)) {
        if (dy < -8) {
            side = YUKA_PLAYER_BELOW;
        } else if (dy >= 8) { // 8 counts here, -8 does not
            side = YUKA_PLAYER_ABOVE;
        }
    } else if (isWithin(dy, 8)) {
        side = dx < 0 ? YUKA_PLAYER_RIGHT : YUKA_PLAYER_LEFT;
    }
    VARS(Vars_Yuka, e)->yukaFlags |= side;
}

// The collision check of one frame: all hit tests, then the candidate lists are emptied. Called by multiplay_main and sr_main.
void CheckHits(void) {
    CheckHitPairs();
    CheckInit();
}

// Hit test of an object and one of its candidates. When their hitboxes overlap, the handler for the hurt type of a and the hit type
// of b runs with the direction from a to b. Returns TRUE when it took the hit. Then both remember the direction away from the
// other, except when the handler returned 2 (an item was picked up).
BOOL HitTestPair(Entity *a, Entity *b) {
    s32 dx, dy;
    u8 direction;
    int result;

    if (!isTouching(a, b, hitboxOf(a)->halfHeight + hitboxOf(b)->halfHeight)) {
        return FALSE;
    }
    dx = distanceX(a, b);
    dy = distanceY(a, b);
    if (!(a->statusFlags & STATUS_HIT_FROM_POS)) {
        dx += hitboxOf(a)->offsetX;
        dy += hitboxOf(a)->offsetY;
    }
    if (!(b->statusFlags & STATUS_HIT_FROM_POS)) {
        dx -= hitboxOf(b)->offsetX;
        dy -= hitboxOf(b)->offsetY;
    }
    direction = CalculateDirectionTo(dx, dy, 0, 0);
    result = hitHandlerTable[hitHandlerIndex[b->hitType * 64 + a->hurtType]](a, b, direction);
    if (result == 0) {
        return FALSE;
    }
    if (result != 2) {
        b->knockbackDirection = direction;
        a->knockbackDirection = direction ^ 0x10;
    }
    return TRUE;
}

// One bit for each player that stands on the ground (z 0) and touches the object. Used by fumi, set30, set66 and warpcenter.
u8 GetTouchingPlayerMask(Entity *e) {
    u8 mask = 0;
    int i;

    for (i = 0; i < 4; i++) {
        Entity *player = playerWork[i].entity;

        if (player != NULL && player->z.HALF.HI == 0 && CheckEntityTouch(e, player)) {
            mask |= 1 << i;
        }
    }
    return mask;
}
