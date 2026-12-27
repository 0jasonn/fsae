#ifndef ENGINE_SOUND_SNDSTATE_START_API_H
#define ENGINE_SOUND_SNDSTATE_START_API_H

// Functions defined in src/engine/sndstate_start*.cpp.

#include "engine/entity.h"

extern "C" {
s32 NNS_SndArcPlayerStartSeq(void *obj, s32 index);
}

#endif
