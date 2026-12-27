#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndvoice.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndtable_api.h"

// Functions in this file (provisional names): the sound table of 0x24-byte records at sndPlayerTable_playableSeqCount (halfword at +0),
// sndPlayerTable_channelMask (word at +4) and sndPlayerTable_volume (byte at +8).
//   NNS_SndPlayerSetPlayerVolume (NNS_SndPlayerSetPlayerVolume), NNS_SndPlayerSetPlayableSeqCount (NNS_SndPlayerSetPlayableSeqCount), NNS_SndPlayerSetAllocatableChannel (NNS_SndPlayerSetAllocatableChannel)


// NNS_SndPlayerSetPlayerVolume (0x020bf7c8): sets the byte at +8 of the record of the index.
extern "C" void NNS_SndPlayerSetPlayerVolume(s32 index, u8 value);
void NNS_SndPlayerSetPlayerVolume(s32 index, u8 value) {
    sndPlayerTable[index].volume = value;
}

// NNS_SndPlayerSetPlayableSeqCount (0x020bf7e0): sets the halfword at +0 of the record of the index (stored as a word).
void NNS_SndPlayerSetPlayableSeqCount(s32 index, u32 value) {
    sndPlayerTable[index].playableSeqCount = (u16)value;
}

// NNS_SndPlayerSetAllocatableChannel (0x020bf800): sets the word at +4 of the record of the index.
extern "C" void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 value);
void NNS_SndPlayerSetAllocatableChannel(s32 index, s32 value) {
    sndPlayerTable[index].channelMask = value;
}
