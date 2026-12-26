#pragma opt_common_subs off
#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/tile_file_header.h"

// Object at menu + 0x40500: slot 2 finds a resource of a mounted archive by tag and name
struct LangSource {
    virtual void *Slot0(void);
    virtual void *Slot1(void);
    virtual void *FindChunk(u32 tag, void *name);
};

typedef struct LangBlock {
    s8 tag[4];
    u32 size;
    u16 count;
    u16 unk_0a;
    u8 data[1];
} LangBlock;

// The table found: its entry count and codes
typedef struct LangTable {
    u16 count;
    void *codes;
} LangTable;

static inline u32 LangBlock_getTag(const s8 *tag) {
    return (tag[0] << 24) | (tag[1] << 16) | (tag[2] << 8) | tag[3];
}

// Menu_FindLangTable(out, name, source) (0x020bf09c): finds the 'mtl1' block of the 'NTLI' file of that name (version 2.0)
// and returns its table; 0 when the file or the block is missing
s32 Menu_FindLangTable(void *out, void *name, void *source) {
    NTFileHeader *header;
    LangBlock *block;
    s32 i;

    header = (NTFileHeader *)((LangSource *)source)->FindChunk(0x6e746c69, name);
    if (header == NULL) {
        return 0;
    }
    if (NTFileHeader_check(header, 0x4e544c49) == FALSE) {
        return 0;
    }
    {
        u16 major = (header->version >> 8) & 0xff;
        u16 minor = header->version & 0xff;
        if (major != 2 || minor != 0) {
            return 0;
        }
    }
    block = (LangBlock *)((u8 *)header + header->headerSize);
    for (i = 0; i < header->blockCount; i++) {
        switch (LangBlock_getTag(block->tag)) {
        case 0x6d746c31: // mtl1
            ((LangTable *)out)->count = block->count;
            ((LangTable *)out)->codes = block->data;
            return 1;
        }
        block = (LangBlock *)((u8 *)block + block->size);
    }
    return 0;
}
#pragma opt_common_subs reset
