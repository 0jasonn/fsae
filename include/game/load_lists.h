#ifndef GAME_LOAD_LISTS_H
#define GAME_LOAD_LISTS_H

// The load lists of the scenes (src/game/load_lists.cpp).

#include "types.h"

// One entry of a data load list (DataLoad, Knife_DataLoad_Tbl_Init)
typedef struct DataLoadEntry {
    u32 key;  // resource id (low 24 bits), language kind (bits 24 to 27), bit 31: the list goes on
    u32 dest; // address it is copied to
    u32 size; // bytes; bit 31: LZ compressed; 0: filled in from the resource by Knife_DataLoad_Tbl_Init
} DataLoadEntry;

// One entry of a palette load list (CgLoad)
typedef struct CgLoadEntry {
    u16 cg;   // resource id (low byte) and palette row (high byte)
    u8 slot;  // first palette slot
    u8 count; // rows in the low four bits (0: 16); bit 7: the list goes on
} CgLoadEntry;

extern const DataLoadEntry *dataLoadLists[]; // by DataLoad index, NULL where unused
extern const CgLoadEntry *cgLoadLists[];     // by CgLoad index, NULL where unused
extern DataLoadEntry virtualScreenLoadList[];

#endif
