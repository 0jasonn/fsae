#ifndef UI_WIDGET_CTRL_FLAGS_H
#define UI_WIDGET_CTRL_FLAGS_H

#include "engine/entity.h"

struct CtrlBits;

extern "C" {
void Ctrl_setFlagBits1(CtrlBits *self, s32 a, s32 b);
s32 Ctrl_isReady(void *self);
}

#endif
