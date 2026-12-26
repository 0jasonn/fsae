#ifndef ENGINE_SOUND_SNDARCHIVE_API_H
#define ENGINE_SOUND_SNDARCHIVE_API_H

#include "types.h"

typedef struct SndArchiveEntry {
    u32 offset;
    u32 unk04;
    void *data;
    u32 unk0c;
} SndArchiveEntry;

typedef struct SndArchiveBlock {
    u32 unk00;
    u32 unk04;
    u32 count;
    SndArchiveEntry entries[1];
} SndArchiveBlock;

typedef struct SndArchive {
    u8 header0[0x10];
    u32 offset10;
    u32 unk14;
    u32 offset18;
    u32 unk1c;
    u32 offset20;
    u8 header24[0x0c];
    u32 fileOpen;
    u8 unk34[0x5c];
    SndArchiveBlock *block;
    void *data10;
    void *data18;
    u32 loadBlockList;
} SndArchive;

typedef struct SndArchiveGlobals {
    u8 *current;
    s32 hdr[15];
} SndArchiveGlobals;

extern SndArchiveGlobals sndArcState;

extern "C" {
void NNS_SndArcInitOnMemory(SndArchive *archive, void *image); // NNS_SndArcInitOnMemory
u8 *NNS_SndArcGetCurrent(void);
u8 *NNS_SndArcSetCurrent(u8 *archive);
}
#endif
