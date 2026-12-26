#ifndef KNIFE_COMM_SINGLEPLAY_TUNING_H
#define KNIFE_COMM_SINGLEPLAY_TUNING_H

#include "types.h"

// Tuning values of the partner logic (rodata), read at fixed offsets. Not const, so that the loads are not hoisted above
// the stores; singleplay_movepartner.h needs the const form.
extern u8 singlePlayTuning[];

#endif
