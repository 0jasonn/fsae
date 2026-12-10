#ifndef UI_WIDGET_NTPG_LAYOUT_H
#define UI_WIDGET_NTPG_LAYOUT_H

#include "types.h"
typedef struct Pane Pane;

typedef struct NTPGFile {
    u32 magic;
    u16 byteOrder;
    u16 version;
    u32 fileSize;
    u16 headerSize;
    u16 blockCount;
} NTPGFile;

typedef struct NTPGChunk {
    s8 tag[4];
    u32 size;
} NTPGChunk;

// Known layout prefix through the resource array; later members are not described here.
typedef struct NTPGLayout {
    void *vtable;
    Pane *root;
    s16 x;
    s16 y;
    u16 value;
    u16 unk_0e;
    const char *name;
    u16 resourceCount;
    u16 unk_16;
    void **resources;
} NTPGLayout;

typedef struct NTPGSource NTPGSource;
typedef struct NTPGSourceVTable {
    void *reserved[2];
    void *(*find)(NTPGSource *self, u32 kind, const char *name);
} NTPGSourceVTable;
struct NTPGSource {
    const NTPGSourceVTable *vtable;
};

extern "C" BOOL func_020b4f00(NTPGLayout *self, void *holder, NTPGFile *resource, NTPGSource *source);

#endif
