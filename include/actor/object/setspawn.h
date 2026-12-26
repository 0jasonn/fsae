#ifndef ACTOR_OBJECT_SETSPAWN_H
#define ACTOR_OBJECT_SETSPAWN_H

#include "engine/entity.h"
#include "engine/objwork.h"

// Original name of AssignObj(void *): C++ linkage (_Z9AssignObjPv). Returns 1 when the pointer lies in the object pool.
int AssignObj(void *obj);

// Spawn tables, used only by setspawn.cpp (renamed in scratch/agentC/renames.txt)
extern const u8 Set_SpawnChanceTable[];   // per table index: spawn chance, compared with Random() & 0xff
extern const u8 Set_Kind11Threshold[];   // per GameState.unk_01: threshold for the kind 0x11 record choice
extern const u8 Set_Kind12Threshold[];   // per GameState.heartLevel: threshold for the kind 0x12 record choice
extern const u8 Set_KindRecords[];   // 4-byte record per kind code (3 spawn bytes + pad)
extern const u8 Set_Record11Miss[];   // kind 0x11 record when Random() & 0x1f is at or above the threshold
extern const u8 Set_Record12Miss[];   // kind 0x12 record when Random() & 0x1f is at or above the threshold
extern const u8 Set_Record12Hit[];   // kind 0x12 record when the threshold is at or above the roll
extern const u8 Set_Record11Hit[];   // kind 0x11 record when the threshold is at or above the roll
extern const u8 *const *const *const Set_KindTables[]; // [table index][GameState.unk_01][type class] -> kind table

// Game state and shared spawn counter (declared in other files too)

extern "C" {
void Set_TrySpawnChild(Entity *parent, u8 tableIndex, Entity *target); // 0x0207c408
}

#endif
