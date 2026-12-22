#ifndef KNIFE_SUBTASK_SUBTASK_BG_OFFSET_H
#define KNIFE_SUBTASK_SUBTASK_BG_OFFSET_H

#include "types.h"

// Scroll position of one sub-screen background, kept next to the value written to the register. BG0 to BG3 are at
// 0x0217d314, 0x0217d31c, 0x0217d324 and 0x0217d32c.
typedef struct SubtaskBgOffset {
    s32 x;
    s32 y;
} SubtaskBgOffset;

extern "C" {
extern SubtaskBgOffset data_0217d314;
extern SubtaskBgOffset data_0217d31c;
extern SubtaskBgOffset data_0217d324;
extern SubtaskBgOffset data_0217d32c;

// Each scrolls one background back to the origin.
void subTaskSetBG0Offset_reset(void);
void subTaskSetBG1Offset_reset(void);
void subTaskSetBG2Offset_reset(void);
void subTaskSetBG3Offset_reset(void);
}

#endif
