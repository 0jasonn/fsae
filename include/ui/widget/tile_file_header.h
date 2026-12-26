#ifndef UI_WIDGET_TILE_FILE_HEADER_H
#define UI_WIDGET_TILE_FILE_HEADER_H

#include "types.h"

// Header of the menu resource files ('NTPG' layouts, 'NTMC' item lists); the blocks follow headerSize bytes after its
// start
typedef struct NTFileHeader {
    u32 magic;         // 0x00
    u16 byteOrder;     // 0x04: 0xfeff
    u16 version;       // 0x06: major in the high byte
    u32 fileSize;      // 0x08
    u16 headerSize;    // 0x0c
    u16 blockCount;    // 0x0e
} NTFileHeader;

extern "C" BOOL NTFileHeader_check(void *entry, u32 tag);

#endif
