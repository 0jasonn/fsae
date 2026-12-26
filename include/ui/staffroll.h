#ifndef UI_STAFFROLL_H
#define UI_STAFFROLL_H

#include "engine/entity.h"

extern "C" {
extern "C" void StaffrollLoad(void);
s32 subTask_staffroll_isReady(void); // 0x020ae2e4, src/ui/staffroll.cpp
}

#endif
