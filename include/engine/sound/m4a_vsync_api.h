#ifndef ENGINE_SOUND_M4A_VSYNC_API_H
#define ENGINE_SOUND_M4A_VSYNC_API_H

// Functions defined in src/engine/m4a_vsync*.cpp.

#include "engine/entity.h"

extern "C" {
void SoundNop_0208d5d0(void);
void SoundVSyncOff_rev01(void);
void SoundVSyncOn_rev01(void);
}

extern "C" u16 m4aMusicGetVolume(void);

#endif
