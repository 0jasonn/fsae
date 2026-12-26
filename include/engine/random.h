#ifndef ENGINE_RANDOM_H
#define ENGINE_RANDOM_H

#include "types.h"

// State of Random() (src/gba/gba_objwork.s). com_randomsync sends player 0's value to the others, so that every console
// draws the same numbers. The loading and fade screens put the saved value back, so what they drew does not count.
extern u32 randomSeed;
extern u32 savedRandomSeed; // copy taken at the end of a synchronised frame

#endif
