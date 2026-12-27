#ifndef ENGINE_SOUND_SNDTABLE_API_H
#define ENGINE_SOUND_SNDTABLE_API_H

// Functions defined in src/engine/sndtable*.cpp.

#include "engine/entity.h"

extern "C" {
void NNS_SndPlayerSetPlayableSeqCount(s32 index, u32 value);
}

// Reads up to size bytes at offset of the file block of table entry index into payload; returns the bytes read.
extern "C" s32 NNS_SndArcReadFile(s32 index, void *payload, s32 size, s32 offset);

#endif
