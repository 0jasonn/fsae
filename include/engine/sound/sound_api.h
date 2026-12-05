#ifndef ENGINE_SOUND_SOUND_API_H
#define ENGINE_SOUND_SOUND_API_H

// Functions defined in src/object/sound*.cpp.

#include "engine/entity.h"

extern "C" {
void volumeSet(u32 volume);
void PlSoundReq(Entity *e, u32 sound); // 0x02076f6c
}

#endif
