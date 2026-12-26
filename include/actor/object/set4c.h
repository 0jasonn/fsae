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

extern const EntityFunc set4c_actions[]; // state table indexed by e->action
extern const u16 set4c_frameCounts[];        // (active, rest) frame counts per low nibble of type2
extern const void *const set4c_hitboxes[]; // hitbox per type

void Set4c(Entity *e);       // 0x0205e3b8
void set4c_init(Entity *e);  // 0x0205e3d4

#endif
