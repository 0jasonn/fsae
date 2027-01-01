#ifndef ACTOR_OBJECT_MULTIROOM_H
#define ACTOR_OBJECT_MULTIROOM_H

#include "engine/functions.h"
#include "engine/entity.h"
#include "engine/map_lists.h"   // MapLoadEntry

#include "engine/map_state.h"
#include "engine/bg_buff.h" // layer buffers bgBuffLayer1, bgBuffLayer2

#include "game/triangle.h"          // triangleTable, cleared by MultiRoomInit
extern const MapLoadEntry *const multiRoom_maps[];  // per-room resource list
extern const u16 *const multiRoom_bgAnms[];         // per-room background animation, may be null

void BgAnmInit(u16 *a);                  // 0x02023cc0
void MultiRoomInit(u16 room);            // 0x02056f4c

// bg2StSet has C++ linkage (original bg2StSet()), 0x02057494.
void bg2StSet(void);

#endif
