#ifndef ENGINE_FADE_COMPONENT_H
#define ENGINE_FADE_COMPONENT_H

#include "types.h"

// Fades one colour component towards the fade colour (0x100 = full weight); the result is still scaled by 0x100.
static inline u32 FadeComponent(u32 value, u32 color, u32 weight) {
    return value * (0x100 - weight) + (color << 3) * weight;
}

#endif
