#ifndef ENGINE_MAP_LISTS_H
#define ENGINE_MAP_LISTS_H

#include "types.h"

// Set in MapLoadEntry::id when another entry follows
#define MAP_NEXT 0x80000000

// One entry of the resource lists that MapLoad reads. The ids are zelmap resources (KnifeApp_getZelmapResource).
struct MapLoadEntry {
    u32 id;      // data to load, or a character graphic (CgLoad) when dst is NULL
    void *dst;   // where the data is copied or uncompressed to
    u32 sizeId;  // resource that gives the byte count; its bit 31 says that the data is LZ compressed
};

// src/engine/map_lists.cpp
extern const MapLoadEntry *const frameMapTable[];  // map of each frame (FrameSet)
extern const MapLoadEntry *const partMapTable[];   // map of each room part (PartsSet)

#endif
