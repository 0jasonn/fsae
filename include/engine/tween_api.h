#ifndef ENGINE_TWEEN_API_H
#define ENGINE_TWEEN_API_H

// Functions defined in src/engine/tween*.cpp.

#include "engine/entity.h"

struct TweenEntry;

extern "C" {
void Tween_initWithTable(TweenEntry *self, u32 a, u32 b, u32 c, u32 flag, void *ptr10);
void TweenTable_noopA(void);
void TweenTable_noopB(void);
}

#endif
