#ifndef UI_DOORSEL_H
#define UI_DOORSEL_H

#include "types.h"

// Original name ab_check() (C++ linkage).
void ab_check(void);
// doorsel_appear callee (original GetTablePlNum(short*, unsigned char), mangled _Z13GetTablePlNumPsh)
s16 *GetTablePlNum(s16 *table, u8 index);
extern "C" {
void DoorSelTask(void);
void doorsel_sync(void);
}
void doorsel_shutter(void);
void doorsel_dooropen(void);

#endif
