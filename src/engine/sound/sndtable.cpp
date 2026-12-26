#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndtable_api.h"

// Functions in this file (provisional names): the sound table of 0x24-byte records at sndPlayerTable_playableSeqCount (halfword at +0),
// sndPlayerTable_channelMask (word at +4) and sndPlayerTable_volume (byte at +8).
//   SndTable_SetByte8 (SndTable_SetByte8), SndTable_SetHalf0 (SndTable_SetHalf0), SndTable_SetWord4 (SndTable_SetWord4)

extern u8 sndPlayerTable_playableSeqCount[];
extern u8 sndPlayerTable_channelMask[];
extern u8 sndPlayerTable_volume[];

// SndTable_SetByte8 (0x020bf7c8): sets the byte at +8 of the record of the index.
extern "C" void SndTable_SetByte8(s32 index, u8 value);
void SndTable_SetByte8(s32 index, u8 value) {
    sndPlayerTable_volume[index * 0x24] = value;
}

// SndTable_SetHalf0 (0x020bf7e0): sets the halfword at +0 of the record of the index (stored as a word).
void SndTable_SetHalf0(s32 index, u32 value) {
    *(u32 *)(sndPlayerTable_playableSeqCount + index * 0x24) = (u16)value;
}

// SndTable_SetWord4 (0x020bf800): sets the word at +4 of the record of the index.
extern "C" void SndTable_SetWord4(s32 index, s32 value);
void SndTable_SetWord4(s32 index, s32 value) {
    *(s32 *)(sndPlayerTable_channelMask + index * 0x24) = value;
}
