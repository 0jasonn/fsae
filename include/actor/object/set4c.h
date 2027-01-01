#ifndef ACTOR_OBJECT_SET4C_H
#define ACTOR_OBJECT_SET4C_H

#include "engine/functions.h"

// Set4c actor fields past the shared Entity header.
typedef struct Vars_Set4c {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 restFrames;   // wait before the next activation
    /* 7a */ u16 activeFrames; // length of one activation
    /* 7c */ u16 activeCount;  // countdown while active
    /* 7e */ u16 timer;        // countdown of the wait state
} Vars_Set4c;

void Set4c(Entity *e);       // 0x0205e3b8
void set4c_init(Entity *e);  // 0x0205e3d4

#endif
