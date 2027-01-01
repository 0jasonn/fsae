#ifndef ENGINE_SOUND_SOUND_VOLUME_STATE_H
#define ENGINE_SOUND_SOUND_VOLUME_STATE_H

#include "types.h"

// State of the sound requests (0x02176270): written by sound.cpp and sound_req.cpp, defined in m4a.cpp, which does not
// read it.
typedef struct SoundReqState {
    /* 00 */ u16 volume;      // 0x7f from SoundInit
    /* 02 */ u16 currentSong; // song of the last request, target of the 0x8002xxxx.. commands
    /* 04 */ u8 enabled;      // volumeSet does nothing while this is 0
    /* 05 */ u8 unk_05[3];
} SoundReqState;
extern SoundReqState soundVolumeState;

#endif
