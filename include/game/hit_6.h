#ifndef GAME_HIT_6_H
#define GAME_HIT_6_H

// Functions and data of other units that the hit code uses.
#include "engine/functions.h"

extern "C" void PlSetElectricShock(Entity *e); // shock motion, sound and iframes
extern u8 tartnutGuardSides[];                 // table indexed by the animation state of the target

#endif
