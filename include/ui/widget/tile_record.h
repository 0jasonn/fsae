#ifndef UI_WIDGET_TILE_RECORD_H
#define UI_WIDGET_TILE_RECORD_H

// The header of a texture ('NTTF' resource): the blit functions and the texel pickers (texel_picker.h) read it.

#include "types.h"

typedef struct TileRecord {
    u16 width;          // 0x00
    u16 height;         // 0x02
    u8 kind;            // 0x04
    u8 flag;            // 0x05
    u16 offset;         // 0x06: in halfwords from the cells
    u8 reserved[8];     // 0x08
    u8 cells[1];        // 0x10
} TileRecord;

#endif
