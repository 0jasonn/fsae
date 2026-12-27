#ifndef KNIFE_COMM_SINGLEPLAY_2_H
#define KNIFE_COMM_SINGLEPLAY_2_H

#include "types.h"
#include "engine/player.h"
#include "knife/comm/single_play.h"

// Data block of a player (0x70 bytes, data_0212caf0 and data_0212cb60; provisional name)
typedef struct SpPlayerBlock {
    u8 unk_00[0x18];
    Entity *heldEntity; // 0x18: what the player is lifting or pulling
    u8 unk_1c[0x70 - 0x1c];
} SpPlayerBlock;

// SinglePlay work pair (the local object the pause and warp code builds on the stack): the two player pointers, their
// data pointers, entities and position differences.
typedef struct SpWorkPair {
    PlayerData *player0;    // 0x00
    PlayerData *player1;    // 0x04
    void *data0;            // 0x08: data_0212caf0 or data_0212cb60 (SpPlayerBlock)
    void *data1;            // 0x0c
    Entity *entity0;        // 0x10: player0->entity
    Entity *entity1;        // 0x14: player1->entity
    u16 heldKeys;
    u16 pressedKeys;
    u16 prevKeysOn;
    u16 followKeys;
    s16 targetX;
    s16 targetY;
    s16 diffX;              // 0x24: entity0 x minus entity1 x (negated by PlayerChange)
    s16 diffY;              // 0x26
    s16 distX;              // 0x28: absolute diffX
    s16 distY;              // 0x2a: absolute diffY
    s16 targetDiffX;
    s16 targetDiffY;
    s16 targetDistX;
    s16 targetDistY;
    s16 nearRangeX;
    s16 nearRangeY;
    u8 moveMode;
    u8 unk_39;
    u8 nearFlag;            // 0x3a: set when both distances are below 0x20
    u8 logAdded;
    u8 speedDiffers;
} SpWorkPair;

// singlePlayTuning, the rodata block of tuning values, is declared by each user: the partner update must read it as const
// (its loads are hoisted), while the enemy check and the formation code must not.

// Table of s16 offset pairs indexed by the animation state (symbols.txt: singlePlayTruckOffsets); UpdateTruck reads it.
extern s16 singlePlayTruckOffsets[];

// Frame counter block (symbols.txt: frameCounter); this unit reads its byte at +0x13.
#include "engine/frame_counter.h"

// Functions the SinglePlay update code calls (plain names, original signatures with this as void *).
extern "C" {
void Knife_Single_SinglePlay_SinglePlayWork_Initialize(void *self, u8 contNo, PlayerData *player0, PlayerData *player1);
void Knife_Single_SinglePlay_UpdateWaitPartner(void *self, PlayerData *player0, PlayerData *player1);
void Knife_Single_SinglePlay_UpdatePause(void *self, PlayerData *player0, PlayerData *player1);
BOOL Knife_Single_SinglePlay_UpdateFormationMode2p(void *self, SpWorkPair *pair);
void Knife_Single_SinglePlay_SinglePlayWork_PlayerChange(void *pair);
// SinglePlayLogList::Initialize (0x0209a060), mangled in symbols.txt; this = the log list.
void _ZN5Knife6Single10SinglePlay17SinglePlayLogList10InitializeEv(void *self);
BOOL Knife_Single_SinglePlay_UpdateTruck(void *self, SpWorkPair *pair);
BOOL Knife_Single_SinglePlay_WarpPartner(void *self, PlayerData *player0, PlayerData *player1);
BOOL Knife_Single_SinglePlay_WarpPartnerToTarget(void *self, PlayerData *player0, PlayerData *player1, s16 x, s16 y);
BOOL Knife_Single_SinglePlay_UpdateStopWarp(void *self, SpWorkPair *pair);
BOOL Knife_Single_SinglePlay_UpdateWallCheck(void *self, SpWorkPair *pair);
void Knife_Single_SinglePlay_UpdateNear(void *self, SpWorkPair *pair);
void Knife_Single_SinglePlay_UpdateFar(void *self, SpWorkPair *pair);
}

#endif
