#ifndef UI_WIDGET_PAGE_H
#define UI_WIDGET_PAGE_H

#include "types.h"
#include "ui/widget/tile_file_header.h"
#include "engine/resource_accessor.h"
#include "ui/widget/pane.h"

typedef struct NTPGChunk {
    s8 tag[4];
    u32 size;
} NTPGChunk;

namespace ntmv {
namespace m2d {

// A page of the manual: a tree of panes, built by Layout_build from its NTPG file (the class name is from the ROM's
// type information)
class Page {
public:
    virtual void release(void *holder); // releases the panes and the resources

    /* 04 */ Pane *root;
    /* 08 */ s16 width;
    /* 0a */ s16 height;
    /* 0c */ u16 backgroundColor; // BGR555
    /* 10 */ const char *name;
    /* 14 */ u16 resourceCount;
    /* 18 */ void **resources;
    /* 1c */ s16 minHeight;       // the background is drawn at least down to this row
}; // 0x20 bytes

}
}

using ntmv::m2d::Page;

extern "C" void *_ZTVN4ntmv3m2d4PageE[]; // the vtable of Page (the first slot is entry 2)

extern "C" {
Page *Page_init(Page *self);
Page *Page_create(void *holder);             // manual_viewer.cpp
void Page_delete(void *holder, Page *page);  // manual_viewer.cpp
BOOL Layout_build(Page *self, void *holder, NTFileHeader *resource, ResourceAccessor *source);
void Page_freeBlock(void *holder, void *block);
void Page_releasePane(void *holder, Pane *pane);
void **Page_allocPtrArray(void *owner, s32 count);
void Page_setPaneOffsets(Page *self, void *ctx);
void Page_draw(Page *self, void *buffer);
void Page_fillBackground(Page *self, const void *buffer);
}
void Page_getBounds(s16 *dst, const Page *src);

#endif
