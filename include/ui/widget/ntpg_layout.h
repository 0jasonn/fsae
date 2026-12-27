#ifndef UI_WIDGET_NTPG_LAYOUT_H
#define UI_WIDGET_NTPG_LAYOUT_H

#include "types.h"
#include "ui/widget/tile_file_header.h"
typedef struct Pane Pane;

typedef struct NTPGChunk {
    s8 tag[4];
    u32 size;
} NTPGChunk;

// A page of the manual (class Page), built by Layout_build from its NTPG file
typedef struct NTPGLayout {
    void *vtable;        // 0x00
    Pane *root;          // 0x04
    s16 width;           // 0x08
    s16 height;          // 0x0a
    u16 backgroundColor; // 0x0c: BGR555
    u16 unk_0e;
    const char *name;    // 0x10
    u16 resourceCount;   // 0x14
    u16 unk_16;
    void **resources;    // 0x18
    s16 minHeight;       // 0x1c: the background is drawn at least down to this row
} NTPGLayout;

// ntmv::m2d::ResourceAccessor (name from the ROM's type information): finds the files of a layout by type (a four
// character code, the name of the directory) and name. Declared without definitions, so no vtable is emitted. The method
// names are provisional; the functions of the only implementation, ArcResourceAccessor, are in src/engine/rec_*.cpp.
class ResourceAccessor {
public:
    virtual void *dtor(void);
    virtual void deletingDtor(void);
    virtual void *findCommon(u32 type, const char *name);  // <root>/<type>/<name>
    virtual void *find(u32 type, const char *name);        // in the directory of the variant when one is set
    virtual void setVariant(u32 variant);                  // two character code
    virtual BOOL exists(u32 type, u16 variant, const char *name);
};

extern "C" BOOL Layout_build(NTPGLayout *self, void *holder, NTFileHeader *resource, ResourceAccessor *source);

#endif
