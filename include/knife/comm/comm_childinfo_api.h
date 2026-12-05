#ifndef KNIFE_COMM_COMM_CHILDINFO_API_H
#define KNIFE_COMM_COMM_CHILDINFO_API_H

// Functions defined in src/engine/comm_childinfo*.cpp.

#include "engine/entity.h"

extern "C" {
void *Knife_Comm_ChildInfo_ChildInfo(void *self);
void Knife_Comm_ChildInfo_cleanup(void *self); // src/knife/comm/knife_comm_a2.cpp (0x0209a854)
}

#endif
