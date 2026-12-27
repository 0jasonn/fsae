#ifndef ENGINE_SOUND_SNDARCHIVE_API_H
#define ENGINE_SOUND_SNDARCHIVE_API_H

#include "types.h"
#include "sdk/fs/fs_file.h"

// Sound archive (the SDAT file of the NITRO-System sound library). Offsets in the file header are from the start of the
// file, offsets in the info block from the start of that block; 0 means the part is missing.

// One file of the archive
typedef struct SndArchiveEntry {
    u32 offset;  // 0x00: in the archive
    u32 size;    // 0x04
    void *data;  // 0x08: address in memory, NULL while the file is not loaded
    u32 unk0c;
} SndArchiveEntry;

// File table (FAT block)
typedef struct SndArchiveBlock {
    u32 unk00;
    u32 unk04;
    u32 count;                  // 0x08
    SndArchiveEntry entries[1]; // 0x0c
} SndArchiveBlock;

// Info block: one table of entries for each kind of sound data
typedef struct SndArchiveInfo {
    u32 unk00;
    u32 unk04;
    u32 seqOffset;     // 0x08: sequences (NNS_SndArcGetSeqInfo, MenuSoundEntry)
    u32 seqArcOffset;  // 0x0c: sequence archives
    u32 bankOffset;    // 0x10: banks (SndStateBankEntry)
    u32 waveArcOffset; // 0x14: wave archives (SndStateAcquireDescriptor)
    u32 playerOffset;  // 0x18: players (SndArchivePlayerInfo)
    u32 groupOffset;   // 0x1c: groups (SndArchiveGroupInfo)
} SndArchiveInfo;

// Table of one kind in the info block
typedef struct SndArchiveOffsetTable {
    u32 count;
    u32 offsets[1];
} SndArchiveOffsetTable;

typedef struct SndArchivePlayerInfo {
    u8 seqMax;       // 0x00: most sequences at the same time
    u8 unk_01;
    u16 channelMask; // 0x02
    u32 heapSize;    // 0x04: size of each player heap, 0 for none
} SndArchivePlayerInfo;

// Files that are loaded together
typedef struct SndArchiveGroupItem {
    u8 kind;     // 0x00: 0 sequence, 1 bank, 2 wave archive, 3 sequence archive
    u8 loadFlags; // 0x01
    u8 unk_02[2];
    u32 index;   // 0x04
} SndArchiveGroupItem;

typedef struct SndArchiveGroupInfo {
    u32 count;
    SndArchiveGroupItem items[1];
} SndArchiveGroupInfo;

typedef struct SndArchive {
    u8 header0[0x10];
    u32 symbolOffset;       // 0x10
    u32 symbolSize;         // 0x14
    u32 infoOffset;         // 0x18
    u32 infoSize;           // 0x1c
    u32 fatOffset;          // 0x20
    u8 header24[0x0c];
    u32 fileOpen;           // 0x30
    FSFile file;            // 0x34: the open archive file
    u8 unk7c[0x90 - 0x7c];
    SndArchiveBlock *block; // 0x90: file table
    void *symbol;           // 0x94
    SndArchiveInfo *info;   // 0x98
    u32 loadBlockSize;      // 0x9c: most bytes read at once, 0 for no limit
} SndArchive;

typedef struct SndArchiveGlobals {
    SndArchive *current;
    s32 hdr[15];
} SndArchiveGlobals;

extern SndArchiveGlobals sndArcState;

extern "C" {
void NNS_SndArcInitOnMemory(SndArchive *archive, void *image); // NNS_SndArcInitOnMemory
SndArchive *NNS_SndArcGetCurrent(void);
SndArchive *NNS_SndArcSetCurrent(SndArchive *archive);
}
#endif
