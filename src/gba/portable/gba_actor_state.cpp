#include "engine/functions.h"
#include "engine/player.h"
#include "engine/player_item.h"
#include "game/keyread.h"

// C++ version of a part of src/gba/gba_actor.s for the portable build: actions, knockback, motion and input of the players. Same
// behaviour as the assembly, not the same bytes.

#define ACTION_NORMAL 1
#define ACTION_HOLE 3
#define ACTION_FROZEN 9
#define ACTION_CARRIED 0xb
#define ACTION_RIDE 0x13

#define ITEM_SLOT_COUNT 4

// motionId; the low byte is the index of the animation, from 0xa8 on without the facing
#define FACING_MOTIONS 0xa8
#define MOTION_WALK 4
#define MOTION_KNOCKBACK 0x14
#define MOTION_DIVE 0x1b0
#define MOTION_PUSH 0x230

#define KNOCKBACK_SPEED 0x280

PlayerData *playerOf(const Entity *e) {
    return playerWorkPtrs[e->type];
}

// Changes the action of the player and runs it at once.
void PlRunNewState(Entity *e, PlayerData *player, int state) {
    player->state = 0;
    e->action = state;
    e->subAction = 0;
    e->unk_16 = 0;
    PlMain(e);
}

// Runs the action that something has asked for in PlayerData.state. TRUE: it has run, the action that called this has to return at once.
BOOL PlCheckNewState(Entity *e) {
    PlayerData *player = playerOf(e);

    if (player->state == 0) {
        return FALSE;
    }
    PlRunNewState(e, player, player->state);
    return TRUE;
}

static inline void setAction(Entity *e, int action) {
    e->action = action;
    e->subAction = 0;
    e->unk_16 = 0;
}

// From the next frame on the player walks around.
void PlSetNormalAction(Entity *e) {
    setAction(e, ACTION_NORMAL);
}

// From the next frame on the player is in the boat.
void PlSetRideAction(Entity *e) {
    setAction(e, ACTION_RIDE);
}

// Next step of an action.
void PlNextSubAction(Entity *e) {
    e->subAction++;
}

// The player lets go of what it holds or grips.
void PlClearHeldObject(void *data) {
    PlayerData *player = (PlayerData *)data;

    player->heldObject = 0;
    player->unk_01 = 0;
    VARS(PlayerVars, player->entity)->carried = NULL;
}

// The player stands and walks again. Used at the end of other actions and by many objects.
void PlResetToNormal(Entity *e) {
    PlayerData *player;

    PlSetNormalAction(e);
    e->spriteSettings.draw = 1;
    player = playerOf(e);
    player->statusFlags &= 0xfefe;
    player->swimState = 0;
    player->state = 0;
    PlSetStandMotion(e);
}

// The player does not walk in this frame; AfterPlayer takes the bit away.
void PlStopMoveThisFrame(PlayerData *player) {
    player->moveLock |= 0x10;
}

// TRUE when the player is not pushed back at all: it is held or protected, or does something that does not allow it.
static BOOL isKnockbackBlocked(const Entity *e, const PlayerData *player, int duration) {
    BOOL isPulled = player->paletteBits.bind != 0 && ((player->magnetFlags & 0x80) || player->floorIgnoreTimer != 0);

    if ((!isPulled && (player->bindFlags & 0x80)) || player->floorType == 0xff || e->action == ACTION_HOLE ||
        (player->swimState != 0 && (player->swimState & 0xf) != 1)) {
        return TRUE;
    }
    // A negative time, which is counted up, has no other conditions. heldObject: gripping or lifting, not carrying
    return duration > 0 && (e->action == ACTION_CARRIED || player->hitFlags != 0 || player->jumpStatus != 0 ||
                            (player->magnetFlags & 0x40) || (u8)(player->heldObject - 1) < 3);
}

// Pushes the player back after a hit, one frame. Used by the actions in which the player can be hit. The time counts to 0 from both
// sides: a positive one does nothing in its last frame, a negative one still pushes.
void PlUpdateKnockback(Entity *e) {
    PlayerData *player = playerOf(e);
    int duration = (s8)e->knockbackDuration;

    if (duration == 0) {
        return;
    }
    if (isKnockbackBlocked(e, player, duration)) {
        duration = 1; // ends now
    }
    e->knockbackDuration = duration + (duration < 0 ? 1 : -1);
    if (duration == 1) {
        return;
    }
    player->bindFlags &= ~0x20;
    if (((player->paletteBits.pairRole & 2) || (s8)e->iframes > 0) && player->swimState == 0 && e->action != ACTION_FROZEN &&
        player->jumpStatus == 0) {
        PlCancelItems(e);
        player->motionId = MOTION_KNOCKBACK;
    }
    LinearMoveSlide(e, KNOCKBACK_SPEED, e->knockbackDirection);
}

// A walking player who walks against a wall for four frames shows the motion of pushing. pushTimer counts down elsewhere: with bit 7 the
// player does not push, other values keep the motion.
static void selectPushMotion(Entity *e, PlayerData *player) {
    if (player->facingLock != 0 || (player->pushTimer & 0x80)) {
        return;
    }
    if (player->pushTimer == 0) {
        if (!PlIsPushingWall(e, player)) {
            e->subtimer = 0;
            return;
        }
        if (e->subtimer + 1 < 4) {
            e->subtimer++;
            return;
        }
    }
    player->pushDirection = e->animationState;
    player->motionId = MOTION_PUSH;
}

// Picks the motion of this frame: that of the most important item, if it counts more than what the player does, or swimming, or pushing.
// Otherwise the action has set it.
static void selectMotion(Entity *e, PlayerData *player) {
    const PlayerItemSlot *slot = playerItemSlots[e->type];
    int priority = 0;
    int motion = 0;
    int i;

    for (i = 0; i < ITEM_SLOT_COUNT; i++, slot++) {
        if (slot->animPriority > priority) {
            priority = slot->animPriority;
            motion = slot->motionId;
        }
    }
    if (player->animPriority < priority) {
        player->motionId = motion;
        e->spriteIndex = motion >> 8;
    } else if (player->swimState != 0) {
        if (player->swimState & 0x80) {
            player->motionId = MOTION_DIVE;
        }
    } else if (player->motionId == MOTION_WALK) {
        selectPushMotion(e, player);
    }
}

// Starts the animation that belongs to the motion and the facing, if it is another one. PlMain uses it after every action.
void PlUpdateAnimation(Entity *e) {
    PlayerData *player = playerOf(e);
    int animation, sprite;

    e->spriteSettings.flipX = e->animationState >= 5;
    player->pushDirection = 0xff;
    selectMotion(e, player);
    animation = player->motionId & 0xff;
    if (animation < FACING_MOTIONS) {
        animation += facingOf(e);
    }
    sprite = player->motionId >> 8;
    if (sprite != e->spriteIndex || animation != e->animIndex) {
        e->spriteIndex = sprite;
        InitAnimationLoadGfx(e, animation, sprite);
    }
}

// Direction of the held keys.
void PlReadInputDirection(Entity *e) {
    playerOf(e)->inputDirection = plKeyDirections[(keysHeld & 0xff) >> 4];
}

// One step of the player in its direction. Players with bit 7 of type2 do not look for walls first. Used for walking and by the boots.
void PlMoveStep(Entity *e) {
    if (!(e->type2 & 0x80)) {
        PlSetWallFlags(e);
    }
    LinearMoveSlide(e, (u16)e->speed, e->direction);
}
