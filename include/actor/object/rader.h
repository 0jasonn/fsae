#ifndef ACTOR_OBJECT_RADER_H
#define ACTOR_OBJECT_RADER_H

#include "engine/functions.h"

extern "C" {
void radarRefresh(void); // 0x02062fcc (radarRefresh), called by multiplay_main each frame
}

#endif
