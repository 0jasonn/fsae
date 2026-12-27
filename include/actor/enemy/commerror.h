#ifndef ACTOR_ENEMY_COMMERROR_H
#define ACTOR_ENEMY_COMMERROR_H

// Communication error check (src/knife/comm/commerror.cpp).
#include "engine/functions.h"
#include "knife/comm/comm.h"

int CommStatusSync(u8 status);        // original CommStatusSync(unsigned char), mangled _Z14CommStatusSynch
extern "C" int comerror_error_check(u8 value); // original error_check(unsigned char), plain name

#endif
