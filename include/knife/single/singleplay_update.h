#ifndef KNIFE_SINGLE_SINGLEPLAY_UPDATE_H
#define KNIFE_SINGLE_SINGLEPLAY_UPDATE_H

#include "types.h"

// Rodata tables read by the SinglePlay update functions (UpdateWallCheck, UpdateFormationMode, UpdateNear, UpdateFar).
// Offsets are (x, y) pairs of s16, indexed by the facing of the leader (animationState, 0/2/4/6, or (animationState >> 1)
// with the second halfword for y).
extern s16 data_020ddaa0[];     // +18 / -18
extern u16 data_020ddab4[4];    // key masks per facing
extern u16 data_020ddaa4[4];    // key masks per facing (UpdateNear)
extern u16 data_020ddaac[4];    // key masks per facing (UpdateNear), second copy
extern s16 data_020ddac4[];     // 12 pixel offsets
extern s16 data_020ddad4[];     // 8 pixel offsets
extern s16 data_020ddae4[];     // 16 pixel offsets
extern const s16 data_020ddaf4[]; // 18 pixel offsets (const: the scheduler hoists its loads above the stores, UpdateFormationMode)
extern s16 data_020ddb04[];     // 18 pixel offsets indexed by animationState
extern s16 data_020ddb14[];     // 12 pixel offsets indexed by animationState

#endif
