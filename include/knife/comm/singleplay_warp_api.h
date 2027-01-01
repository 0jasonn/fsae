#ifndef KNIFE_COMM_SINGLEPLAY_WARP_API_H
#define KNIFE_COMM_SINGLEPLAY_WARP_API_H

// Functions defined in src/knife/comm/singleplay.cpp.

#include "engine/entity.h"

extern "C" {
BOOL Knife_Single_SinglePlay_WarpAtariCheck(void *self, Entity *e);
}

#endif
