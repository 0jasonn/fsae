#ifndef ENGINE_SINE_TABLE_H
#define ENGINE_SINE_TABLE_H

#include "types.h"

// Sine table with 256 steps per turn, 0x100 = 1.0. It holds 320 entries in two arrays that follow each other:
// trigTable[i] is the sine of step i (the code indexes it past its own 64 entries), and sinTable256, which starts a
// quarter turn later, is the cosine of one full turn. So trigTable[i + 0x40] is the cosine of step i.
extern const s16 trigTable[];
extern const s16 sinTable256[];

// Tangent (0x100 = 1.0) of the middle of each of the 64 steps of a quarter turn. CalculateAngle (gba/gba_object.s) looks up
// the quotient of two distances in it to get the angle.
extern const u16 tangentTable[];

#endif
