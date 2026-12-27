#ifndef UI_WIDGET_TILE_RECORD_H
#define UI_WIDGET_TILE_RECORD_H

// Tile map record of texel_picker.cpp (base, cell table, width, height, stride) and the source record that
// the texel pickers (texel_picker.h) read (width and height halfwords, a kind byte at +4, a flag byte at +5, a halfword offset at +6
// and the cells at +0x10).

#include "types.h"

typedef struct TileMap {
    void *vtable;       // 0x00
    u8 *base;           // 0x04
    u32 palette;         // 0x08
    u16 width;          // 0x0c
    u16 height;         // 0x0e
    u32 stride;         // 0x10
    u8 color0Transparent;          // 0x14
} TileMap;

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
