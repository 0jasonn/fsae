#ifdef __MWERKS__
#pragma optimize_for_size on // it has to fit into the space of the assembly
#endif
#include "actor/object/frontcheck.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "engine/player_functions.h"
#include "engine/sfx_queue.h"
#include "game/before_player.h"
#include "game/cockpit.h"
#include "game/frontcheck_af.h"
#include "game/joycdir.h"
#include "game/keyread.h"
#include "game/pause_req.h"

// C++ version of the player part of src/gba/gba_object.s for the portable build: the main function of the players and their normal
// action (walking, sliding, swimming, the pull of a magnetic glove). Same behaviour as the assembly, not the same bytes.

// By Entity.action
extern const EntityFunc plActionTable[] = {
    PlInit,       // 0
    PlNormal,     // 1
    PlCarried,    // 2
    PlHole,       // 3
    PlLedgeJump,  // 4
    PlPushBlock,  // 5
    PlBonk,       // 6
    PlSlopeDash,  // 7
    PlGetItem,    // 8
    PlKobito,     // 9
    PlDead,       // 0xa
    PlSlopeExit,  // 0xb
    PlLiftBlock,  // 0xc
    PlFrozen,     // 0xd
    PlMotion,     // 0xe
    PlAutoWalk,   // 0xf
    PlPullBlock,  // 0x10
    PlDrown,      // 0x11
    PlSink,       // 0x12
    PlRideBoat,   // 0x13
    PlWarpOut,    // 0x14
};

#define ACTION_INIT 0
#define ACTION_NORMAL 1
#define ACTION_KOBITO 9

// Main

// PlayerData.statusFlags
#define STATUS_MOTION_15C 0x0010 // the player only shows motion 0x15c
#define STATUS_NO_PUSH 0x0404
#define STATUS_SLIDE 0x0400 // moves with a fixed speed, also without input
#define STATUS_1000 0x1000

#define HIT_KIND_WALK 8 // bit number of hitCellTable: what walking over a cell does to it

// Main function of the players (objKindMoveFuncs[7]). Runs the action and draws the player. Also called again from inside an action,
// when it has started a new state (PlCheckNewState).
void PlMain(Entity *e) {
    PlayerData *player = playerOf(e);

    if (e->action == ACTION_INIT || !objActionsFrozen) {
        BeforePlayer(e);
        PlReadInputDirection(e);
        callPlayerRoutine(e, plActionTable[e->action]);
    }
    if (!(player->statusFlags & STATUS_1000) && e->z.WORD == 0 && (e->action == ACTION_NORMAL || e->action == ACTION_KOBITO)) {
        CheckHitCellAtEntity(e, HIT_KIND_WALK);
    }
    PlUpdateAnimation(e);
    FrontCheckAF(e, player);
    DrawEntity(e);
}

// Normal action

#define DIRECTION_NONE 0x80 // bit 7 of a direction: no input

#define PUSH_NONE 0x80 // PlayerData.pushTimer

// PlayerData.magnetFlags
#define MAGNET_IN_USE 0x01
#define MAGNET_PULLED 0x40
#define MAGNET_PULLED_BY_PLAYER 0x80 // by the glove of the player in Entity.parent

// The pull of another player's magnetic glove, as long as that player looks at e and uses the glove.
static void followMagnet(Entity *e, PlayerData *player) {
    // By side (animationState / 2) of the other player
    static const s8 targetOffsets[4][2] = {{0, -24}, {24, 0}, {0, 24}, {-24, 0}};
    static const u8 reach[4][2] = {{0x20, 0xff}, {0xff, 0x20}, {0x20, 0xff}, {0xff, 0x20}};
    Entity *other = e->parent;
    int side = other->animationState >> 1;

    if (CheckOverlapFacing(other, e, reach[side][0], reach[side][1]) && (playerOf(other)->magnetFlags & MAGNET_IN_USE)) {
        e->speed = 0x140;
        e->direction = ObjGetDir2(e, other, targetOffsets[side][0], targetOffsets[side][1]);
        callPlayerRoutine(e, PlWalkMove);
    } else {
        player->magnetFlags &= ~MAGNET_PULLED_BY_PLAYER;
    }
}

#define SPEED_WALK 0x133
#define SPEED_SWORD 0xe0  // with PlayerData.actionFlags
#define SPEED_SHIELD 0xc0 // behind the shield and with tame
#define SPEED_NUT 0x30    // more for each speed nut, the third one gives nothing

static s32 getWalkSpeed(const PlayerData *player) {
    s32 speed = SPEED_WALK;
    int shift = player->nutBits.speedShift;

    if (player->shieldStatus != 0 || player->tameState != 0) {
        speed = SPEED_SHIELD;
    } else if (player->actionFlags != 0) {
        speed = SPEED_SWORD;
    }
    if (player->nutBits.speed != 0) {
        speed += SPEED_NUT << (player->nutBits.speed >> 1);
    }
    if (shift != 0) { // the partner: 1 gives 3 times the speed, 2 gives 5 times, 3 gives 6 times
        speed = (speed << (shift & 1)) + (speed << (shift & ~1));
    }
    return speed;
}

// Takes or pushes what is in front. Returns TRUE when the normal action ends here for this frame.
static BOOL checkFront(Entity *e, PlayerData *player) {
    if (e->knockbackDuration == 0 && callPlayerRoutine(e, PlCheckInteract) == ROUTINE_ZERO) {
        PlRunFloorHandler(e);
        return TRUE;
    }
    if (player->statusFlags & STATUS_NO_PUSH) {
        return FALSE;
    }
    if (player->statusFlags == 0) {
        if (player->paletteBits.pairRole & 2) {
            return FALSE;
        }
        if (FrontCheck(e, player) == 2) {
            return TRUE;
        }
    }
    player->pushTimer = 0;
    return FALSE;
}

// PlayerData.jumpStatus
#define JUMP_STARTED 0x80
#define JUMP_MOVING 0xc0 // in the air by a jump or a fall
#define JUMP_KIND 0x0f

static void moveInJump(Entity *e, PlayerData *player) {
    if (!(player->jumpStatus & JUMP_MOVING) && (player->jumpStatus & JUMP_KIND) != 3) {
        e->speed = 0;
        callPlayerRoutine(e, PlIceMove);
    }
    callPlayerRoutine(e, PlWalkMove);
    if (!(e->frame & 2) && player->attackStatus == 0) {
        UpdateAnimationLoadGfx(e, e->spriteIndex);
    }
}

#define SWIM_DIVING 0x80 // PlayerData.swimState
#define SWIM_KIND 0x0f
#define DIVE_TIME 0xf0
#define SPEED_SWIM 0x40
#define SPEED_STROKE 0x180

#define SFX_STROKE 0x68
#define SFX_DIVE 0x69

#define KEY_A 1
#define KEY_B 2

static void toggleDive(PlayerData *player) {
    player->swimState ^= SWIM_DIVING;
    if (player->swimState & SWIM_DIVING) {
        EnqueueSFX(SFX_DIVE);
        player->diveTimer = DIVE_TIME;
    } else {
        player->diveTimer = 0;
    }
}

// Swimming: glides and gets slower, B dives and comes up, A makes a stroke. Returns TRUE when a stroke was made.
static BOOL swim(Entity *e, PlayerData *player) {
    s32 speed = e->speed - 4;
    u8 timer = player->diveTimer;
    BOOL timedOut = FALSE;
    u32 keys;

    e->groundFxOffsetY = 0;
    e->knockbackDuration = 0;
    e->speed = speed;
    if (speed <= 0) {
        speed = 0;
        e->speed = SPEED_SWIM;
        e->direction = player->inputDirection;
        if ((player->swimState & SWIM_KIND) != 1) {
            return FALSE;
        }
    }
    if (timer != 0) {
        player->diveTimer = --timer;
        timedOut = timer == 0;
    }
    if (timedOut) {
        toggleDive(player);
        // The original tests the key A in a register that still holds the speed here. So in the frame in which the player comes up, it
        // makes a stroke when the speed is odd, no matter what the keys are.
        keys = speed;
    } else {
        keys = keysPressed;
        if (keys & KEY_B) {
            toggleDive(player);
        }
    }
    if (!(keys & KEY_A)) {
        return FALSE;
    }
    e->speed = SPEED_STROKE;
    callPlayerRoutine(e, PlSetDirFromInput);
    return TRUE;
}

#define FLOOR_ICE 0x6c // PlayerData.floorType
#define FLOOR_COLOR_PANEL 4
#define FLOOR_NONE 0xff

#define HIT_FLAGS_BOOTS 0xe0 // PlayerData.hitFlags

// The same test decides about sliding and about the walk motion.
static BOOL isSlipping(const PlayerData *player) {
    return !(player->hitFlags & HIT_FLAGS_BOOTS) && !player->paletteBits.partner && player->floorType == FLOOR_ICE;
}

// Sets direction and speed on land. Returns the direction of the input (bit 7: none).
static u8 steer(Entity *e, PlayerData *player) {
    u8 input;

    e->groundFxOffsetY = 3;
    callPlayerRoutine(e, isSlipping(player) ? PlIceMove : PlSetSlideFromInput);
    if (player->actionFlags & 0x10) { // keeps the direction. Only bit 7 of the result counts, here that of the flags.
        return player->actionFlags;
    }
    input = player->inputDirection;
    e->direction = input;
    if (player->statusFlags & STATUS_SLIDE) {
        e->speed = player->floorType == FLOOR_NONE || player->floorType == FLOOR_COLOR_PANEL ? SPEED_WALK : 0x300;
        if (input & DIRECTION_NONE) {
            input = e->animationState >> 1 << 3; // straight on
            e->direction = input;
        }
    }
    return input;
}

// What walk does after that
#define WALK_MOTION 1 // walk motion, otherwise stand motion
#define WALK_MOVE 2

static int getWalkMode(const Entity *e, const PlayerData *player, u8 input) {
    if ((input | player->bindFlags) & DIRECTION_NONE) {
        return 0;
    }
    if (player->moveLock != 0) {
        return player->moveLock & 0x10 ? WALK_MOTION : 0;
    }
    if ((player->magnetFlags & MAGNET_PULLED) || e->knockbackDuration != 0 || isSlipping(player)) {
        return WALK_MOTION; // something else moves the player
    }
    return WALK_MOTION | WALK_MOVE;
}

// Walks or stands on the ground, or swims.
static void walk(Entity *e, PlayerData *player) {
    const PlayerData *checked = player;
    u8 input;

    if (player->swimState == 0) {
        input = steer(e, player);
    } else {
        if (swim(e, player)) {
            // Mistake of the original: after the sound of the stroke, its register for the player holds the address of the sound queue (or
            // of its counter, when it was full). getWalkMode then reads the "flags" of the player behind that address. On the DS these are
            // old sound numbers, so some strokes do not move the player in their first frame. The PC port should use the player here.
            checked = (const PlayerData *)(data_021348dc < 8 ? (const void *)data_02134944 : (const void *)&data_021348dc);
            EnqueueSFX(SFX_STROKE);
        }
        input = e->direction;
    }

    int mode = getWalkMode(e, checked, input);

    callPlayerRoutine(e, mode & WALK_MOTION ? PlSetWalkMotion : PlSetStandMotion);
    if (mode & WALK_MOVE) {
        callPlayerRoutine(e, PlWalkMove);
    }
    callPlayerRoutine(e, PlCheckStuckInWall);
    if (e->knockbackDuration == 0 && player->facingLock == 0) {
        JoyCdirSet(e);
    }
}

// Motion 0x15c instead of everything else
static void showMotion15c(Entity *e, PlayerData *player) {
    player->pushTimer = PUSH_NONE;
    e->knockbackDuration = 0;
    player->motionId = 0x15c;
    if (player->prevMotion == (0x15c & 0xff)) {
        UpdateAnimationLoadGfx(e, e->spriteIndex);
    } else {
        player->prevMotion = 0x15c & 0xff; // PlUpdateAnimation does not start the animation again
    }
    JoyCdirSet(e);
}

// Action 1: the player can walk, swim, jump, use items and what is in front.
void PlNormal(Entity *e) {
    PlayerData *player = playerOf(e);

    if (player->statusFlags & STATUS_MOTION_15C) {
        showMotion15c(e, player);
        return;
    }
    if (player->magnetFlags & MAGNET_PULLED_BY_PLAYER) {
        followMagnet(e, player);
    }
    if (player->swimState == 0 && !(player->jumpStatus & JUMP_STARTED)) {
        e->speed = getWalkSpeed(player);
    }

    PlSetWallFlags(e);
    if (callPlayerRoutine(e, PlCheckDeath) == ROUTINE_ZERO) {
        callPlayerRoutine(e, PlStartDead);
        return;
    }
    e->hurtType = 0;
    e->attackKnockback = 2;
    if (PlCheckNewState(e)) {
        return;
    }
    player->pushTimer = PUSH_NONE;
    if (player->jumpStatus == 0 && checkFront(e, player)) {
        return;
    }
    e->statusFlags = (e->statusFlags & 0x80) | e->type << 1;
    SetSortPriority(e, 2);
    if (PlRunFloorHandler(e) || PlCheckNewState(e)) {
        return;
    }
    callPlayerRoutine(e, PlUpdateItems);
    PlUpdateKnockback(e);
    if (!(player->magnetFlags & MAGNET_PULLED) && player->jumpStatus == 0 && player->moveLock == 0 && PlCheckLedgeJump(e, player)) {
        return;
    }
    if (PlUpdateBootsDash(e)) {
        return;
    }
    callPlayerRoutine(e, PlJumpMain);

    if (player->jumpStatus != 0) {
        moveInJump(e, player);
    } else if (e->knockbackDuration != 0) {
        UpdateAnimationLoadGfx(e, e->spriteIndex);
    } else {
        walk(e, player);
    }
}

// Rupees that the next revival costs. The cockpit shows it.
u32 PlGetReviveCost(void) {
    return plReviveCostTable[gameState.reviveCount < 10 ? gameState.reviveCount : 9];
}
