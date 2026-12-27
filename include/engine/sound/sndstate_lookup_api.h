#ifndef ENGINE_SOUND_SNDSTATE_LOOKUP_API_H
#define ENGINE_SOUND_SNDSTATE_LOOKUP_API_H

// Functions defined in src/engine/sndstate_lookup*.cpp.

#include "engine/entity.h"

extern "C" {
u8 *NNS_SndArcGetSeqInfo(s32 index);
u8 *NNS_SndArcGetSeqArcInfo(s32 index);
u8 *NNS_SndArcGetBankInfo(s32 index);
u8 *NNS_SndArcGetWaveArcInfo(s32 index);
u8 *NNS_SndArcGetPlayerInfo(s32 index);
}

#endif
