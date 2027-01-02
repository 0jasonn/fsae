#ifndef ENGINE_INTERACT_LIST_H
#define ENGINE_INTERACT_LIST_H

#include "engine/entity.h"

// Objects that a player can use with the A button in this frame (PlCheckInteract), filled from the front, NULL behind the last one.
#define INTERACT_COUNT 64
extern Entity *plScratchBuffer[INTERACT_COUNT]; // pl_init clears 0x140 bytes from here on

extern "C" void RegisterInteractEntity(Entity *e);
extern "C" void UnregisterInteractEntity(Entity *e);

#endif
