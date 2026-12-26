#ifndef UI_WIDGET_NTPG_LAYOUT_H
#define UI_WIDGET_NTPG_LAYOUT_H

#include "types.h"
#include "ui/widget/tile_file_header.h"
typedef struct Pane Pane;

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
