#ifndef KNIFE_COMM_COMM_CHILDINFO_API_H
#define KNIFE_COMM_COMM_CHILDINFO_API_H

// Functions defined in src/engine/comm_childinfo*.cpp.

#include "engine/entity.h"

extern "C" {
void *Knife_Comm_ChildInfo_ChildInfo(void *self);
extern void *_ZTVN5Knife4Comm9ChildInfoE[]; // the first slot is entry 2
void *_ZN5Knife4Comm9ChildInfo4dtorEv(void *self); // the destructor as a function, for the array
void Knife_Comm_ChildInfo_cleanup(void *self); // src/knife/comm/knife_comm_a2.cpp (0x0209a854)
}

#endif
