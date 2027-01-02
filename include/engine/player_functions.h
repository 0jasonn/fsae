#ifndef ENGINE_PLAYER_FUNCTIONS_H
#define ENGINE_PLAYER_FUNCTIONS_H

#include "engine/functions.h"
#include "engine/obj_list.h"
#include "engine/player.h"

// Routines of the players (gba_actor, gba_object, gba_core, gba_misc).
// BOOL results: where a comment says "new state", TRUE means that a new state has started and its frame is already done, so that the
// action has to return at once. In the original such a routine returns from its caller.

// Values of PlayerData.floorType (offsets into plFloorHandlerTable)
enum {
    FLOOR_PASSAGE_FIRST = 0x20, // four passages for small players
    FLOOR_PASSAGE_LAST = 0x2c,
    FLOOR_UNKNOWN_TILE = 0x30, // the cell has no act tile of its own
    FLOOR_DROP_HELD = 0xac,
    FLOOR_END_SWIM_2 = 0xb0,
    FLOOR_END_SWIM_3 = 0xb4
};

// Bits of PlayerData.statusFlags
#define PL_STATUS_SMALL 0x80 // shrunk

extern PlayerData *playerWorkPtrs[];

// 0 up, 1 right, 2 down, 3 left
static inline int facingOf(const Entity *e) {
    return e->animationState >> 1;
}

extern "C" {
// gba_actor_state.cpp
PlayerData *playerOf(const Entity *e);
void PlRunNewState(Entity *e, PlayerData *player, int state);
BOOL PlCheckNewState(Entity *e); // new state
void PlSetNormalAction(Entity *e);
void PlSetRideAction(Entity *e);
void PlNextSubAction(Entity *e);
void PlStopMoveThisFrame(PlayerData *player);
void PlUpdateKnockback(Entity *e);
void PlUpdateAnimation(Entity *e);
void PlReadInputDirection(Entity *e);
void PlMoveStep(Entity *e);
// gba_actor_floor.cpp
const u16 *FindPair(u32 key, const u16 *list);
BOOL PlRunFloorHandler(Entity *e); // new state
BOOL PlFloorHole(Entity *e, PlayerData *player); // new state
BOOL PlCheckLedgeJump(Entity *e, PlayerData *player); // new state
void PlCheckJumpToUpperFloor(PlayerData *player);
// gba_actor_boots.cpp
BOOL PlUpdateBootsDash(Entity *e); // new state

// Routines that are still assembly. They take the entity in r0, some also its PlayerData in r1, and may change all registers.
void PlCheckDeath(Entity *e);    // ROUTINE_ZERO: the player dies now
void PlStartDead(Entity *e);     // starts the action PlDead and runs its first frame; always ROUTINE_LEFT
void PlCheckInteract(Entity *e); // ROUTINE_ZERO: the player has taken or used the object in front
void PlUpdateItems(Entity *e);
void PlJumpMain(Entity *e);
void PlWalkMove(Entity *e);
void PlIceMove(Entity *e);
void PlSetDirFromInput(Entity *e);
void PlSetSlideFromInput(Entity *e);
void PlSetWalkMotion(Entity *e);
void PlSetStandMotion(Entity *e);
void PlCheckStuckInWall(Entity *e);

// Actions of the players
void PlInit(Entity *e);
void PlNormal(Entity *e);
void PlCarried(Entity *e);
void PlHole(Entity *e);
void PlLedgeJump(Entity *e);
void PlPushBlock(Entity *e);
void PlBonk(Entity *e);
void PlSlopeDash(Entity *e);
void PlGetItem(Entity *e);
void PlKobito(Entity *e);
void PlDead(Entity *e);
void PlSlopeExit(Entity *e);
void PlLiftBlock(Entity *e);
void PlFrozen(Entity *e);
void PlMotion(Entity *e);
void PlAutoWalk(Entity *e);
void PlPullBlock(Entity *e);
void PlDrown(Entity *e);
void PlSink(Entity *e);
void PlRideBoat(Entity *e);
void PlWarpOut(Entity *e);

// Calls a player routine that may be assembly (in the bridge). The result is for routines that answer with the zero flag or return
// from their caller. A C++ routine gives no useful result.
enum { ROUTINE_ZERO, ROUTINE_NOT_ZERO, ROUTINE_LEFT };
int callPlayerRoutine(Entity *e, EntityFunc routine);

// Runs a floor handler of gba_core.s (in the bridge). Returns like PlCheckNewState.
BOOL callFloorHandler(Entity *e, PlayerData *player, int prevCell, int floorType, VoidFunc handler);
}

extern const EntityFunc plActionTable[]; // by Entity.action

#endif
