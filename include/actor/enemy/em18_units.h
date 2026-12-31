#ifndef ACTOR_ENEMY_EM18_UNITS_H
#define ACTOR_ENEMY_EM18_UNITS_H

#include "engine/functions.h"

// Type 0 handler of em18 (em18.cpp).
void em18_type0(Entity *e);

// Sets up the rock-on state of type 0 (em18.cpp).
void type0rockonSet(Entity *e);

// Hitbox of em06, used by em18 too (em06.cpp).
extern const u8 em06_hitbox[];

// Turn of the actor: getdir alternates a 0x70 flag (wide or narrow turn).
typedef struct Vars_em18 {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ u8 turnFlag;
} Vars_em18;

#define VARS_EM18(e) VARS(Vars_em18, e)

// Picks a new direction from the facing towards the parent, with a random offset.
void getdir(Entity *e);

#endif
