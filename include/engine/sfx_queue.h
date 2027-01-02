#ifndef ENGINE_SFX_QUEUE_H
#define ENGINE_SFX_QUEUE_H

#include "types.h"

// Sounds that DrawEntity plays at the place of the next object that it gets (EnqueueSFX)
#define SFX_QUEUE_SIZE 8
extern u8 data_021348dc;                  // number of sounds
extern u16 data_02134944[SFX_QUEUE_SIZE]; // the sounds

#endif
