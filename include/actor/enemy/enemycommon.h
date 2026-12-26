#ifndef ACTOR_ENEMY_ENEMYCOMMON_H
#define ACTOR_ENEMY_ENEMYCOMMON_H

// Declarations for the enemy init helpers of implementer B (0x020458f8 onwards).

#include "engine/functions.h"

// Enemy init table (enemyInitTable): one 16-byte row per objId, eight u16 fields per row.
//   row[0] 0xffff marks an indirect row, row[1] then selects a row array in enemyInitIndirect.
//   row[0] == 0 ends the row; bit 15 of row[0] / row[1] selects the field layout.
extern const u16 enemyInitTable[];
// Row arrays (enemyInitIndirect), indexed by row[1] of an indirect row; each row is indexed by e->type.
extern const u16 *const enemyInitIndirect[];

#include "engine/data_0212c540.h"

// EmMagneMove (magnet-style move towards the players in range) is declared in engine/functions.h.


// Data and helpers used by the enemy registration code
extern const u8 emBossDropTable[];                 // boss drop table, 4 bytes per row
extern u8 itemRegistCount;                         // registered item count, see ItemRegist
extern u8 itemRegistIds[8];                      // registered item ids
extern u8 multiEventTypes[4];                      // 4-entry table written by MultiEventSet

typedef struct ParseTypeTable {
    u32 bits[8];
} ParseTypeTable;
extern const ParseTypeTable parseTypeBitsTable;       // copied to the stack by ParseTypeBits

s32 RegistStopBlock(u16 *list, u8 a);
u8 *Cockpit_GetGfxAddr(s32 index);  // src/game/item.cpp

// Native init lists (rodata) used by the fade_native_init functions
extern const u8 nativeInitListE[];   // nativeInitListE
extern const u8 nativeInitListB[];   // nativeInitListB
extern const u8 nativeInitListD[];   // nativeInitListD
extern const u8 nativeInitListA[];   // nativeInitListA
extern const u8 nativeInitListC[];   // nativeInitListC
extern const u8 nativeInitListF[];
extern const u8 nativeInitListG[];
extern const u8 nativeInitListH[];
extern const u8 nativeInitListI[];
extern const u8 nativeInitListJ[];

// Spawns a child actor of e at the given position offsets (dsd name ObjPosCopyOfs32)
void ObjPosCopyOfs32(Entity *child, Entity *e, s32 a, s32 b);

#endif
