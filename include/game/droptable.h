#ifndef GAME_DROPTABLE_H
#define GAME_DROPTABLE_H

#include "types.h"

// Drop tables (game/droptable.cpp).

extern u8 Set_SpawnChanceTable[];    // per table index: spawn chance, compared with Random() & 0xff
extern u8 Set_Kind11Threshold[];     // per stage: threshold for the kind 0x11 record choice
extern u8 Set_Kind12Threshold[];     // per GameState::heartLevel: threshold for the kind 0x12 record choice
extern u8 ***Set_KindTables[];       // [table index][stage][item level] -> list of 32 kinds
extern u8 Set_KindRecords[][4];      // per kind: set id, type, type2 and an unused byte
extern u8 takara_kindRecords[][4];   // per chest kind: set id, type, type2 and the value written to +0x7e
extern u8 *takara_kindLists[];       // chest kind list per item level
extern u8 *takara_kindListsFlag[];   // the same for the chests with a flag
extern u8 *takara_kindLists2[];      // second chest kind list per item level
extern u8 (*heartLevelTables[])[4];  // per stage: [level][tier of the lowest counter]
extern u16 itemLevelThresholds[];    // rupee gains of the item levels, 8 per stage

#endif
