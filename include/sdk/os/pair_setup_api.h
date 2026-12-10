#ifndef SDK_OS_PAIR_SETUP_API_H
#define SDK_OS_PAIR_SETUP_API_H

// Functions defined in src/engine/pair_setup*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void Pair_Setup(void *buf, s32 n);
#ifdef __cplusplus
}
#endif

#endif
