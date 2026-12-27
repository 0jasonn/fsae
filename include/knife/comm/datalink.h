#ifndef KNIFE_COMM_DATALINK_H
#define KNIFE_COMM_DATALINK_H

#include "engine/functions.h"

// Datalink (the data block of the datalink files): a CRC-16 and the check of a block.
class Datalink {
public:
    static u16 crc(const void *data, u32 size);
    static BOOL verify(const void *data, u32 size);
};

// Reader of a datalink block: the block is checked by Datalink::verify, the entries follow the 16-byte header.
// Head of a datalink block; the entries follow it, then their data
typedef struct DatalinkHeader {
    u8 magic[4];     // 0x00
    u8 version[2];   // 0x04: 1, 1
    u16 entryCount;  // 0x06
    u32 size;        // 0x08: of the whole block
    u16 crc;         // 0x0c: of the data behind the entries
    u16 unk_0e;
} DatalinkHeader;

typedef struct DatalinkEntry {
    u32 offset; // from the first entry
    s32 size;
} DatalinkEntry;

class DatalinkReader {
public:
    DatalinkReader(void);
    ~DatalinkReader(void);
    BOOL initialize(const void *block, u32 blockSize);
    void finalize(void);
    const void *getDataBuffer(s32 index) const;
    s32 getDataSize(s32 index) const;

    const void *block;  // 0x00
    DatalinkEntry *table; // 0x04: the entries, behind the header
    u32 blockSize;      // 0x08
    u8 initialized;     // 0x0c
};

#endif
