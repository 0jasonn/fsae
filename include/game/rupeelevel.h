#ifndef GAME_RUPEELEVEL_H
#define GAME_RUPEELEVEL_H

#include "engine/entity.h"

u32 getRupeeLevel(void);       // 0x02082054, returns 0 to 3 (callers compare it as unsigned)
void rupee_error(u16 message); // 0x02082094, original rupee_error(unsigned short)

#endif
