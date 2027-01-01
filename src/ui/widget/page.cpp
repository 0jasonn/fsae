// ntmv::m2d::Page: a screen layout built from an 'NTPG' file (construction and release, building the pane tree, the
// resource pointer array, drawing, bounds) and the pane factories that the build step calls by block tag.

#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/page.h"
#include "ui/widget/pane.h"
#include "ui/widget/tile_file_header.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/menu.h"

// The context of the pane constructors (PaneCtx), passed by value to the factories
typedef struct LayoutQuad {
    u32 word[4];
} LayoutQuad;

extern "C" {
Pane *Pane_createByTag(void *holder, void *spec, LayoutQuad q);
Pane *Picture_createByTag(void *holder, void *spec, LayoutQuad q);
Pane *TextBox_createByTag(void *holder, void *spec, LayoutQuad q);
Pane *Window_createByTag(void *holder, u32 heap, void *spec, LayoutQuad q);
Pane *Layout_createByTag(void *unused, void *holder, s32 tag, void *spec, const LayoutQuad *q);
}

// Constructor (0x020b4e60)
Page *Page_init(Page *self) {
    *(void **)self = &_ZTVN4ntmv3m2d4PageE[2];
    self->root = NULL;
    self->width = 0;
    self->height = 0;
    self->resourceCount = 0;
    self->resources = NULL;
    self->minHeight = 0;
    return self;
}

// Releases the pane tree and the resources (0x020b4e8c).
void Page::release(void *holder) {
    Page_releasePane(holder, root);
    Page_freeBlock(holder, resources);
}

// Frees the block when it is not NULL (0x020b4eb4).
void Page_freeBlock(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// Releases the children of the pane, then frees it.
void Page_releasePane(void *holder, Pane *pane) {
    if (pane == NULL) {
        return;
    }
    pane->release(holder);
    NNS_FndFreeToAllocator(*(void **)holder, pane);
}

// The chunk of the list of resources of a layout ('txl1'); the names are indices into the name block
typedef struct NTPGListEntry {
    u16 nameIndex;
    u16 unk_02;
} NTPGListEntry;

// The page chunk ('pag1')
typedef struct NTPGPageChunk {
    NTPGChunk header;
    s16 width;
    s16 height;
    u16 backgroundColor;
    u16 nameIndex;
} NTPGPageChunk;

// A block of strings ('nap1', 'txp1'): count, then offsets from the offset table
typedef struct NTPGStringBlock {
    NTPGChunk header;
    u32 count;
    u32 offsets[1];
} NTPGStringBlock;

typedef struct NTPGCountChunk {
    NTPGChunk header;
    u16 count;
    u16 unk_0a;
    NTPGListEntry entries[1];
} NTPGCountChunk;

static inline s32 NTPGChunk_getTag(const NTPGChunk *chunk) {
    return (chunk->tag[0] << 24) | (chunk->tag[1] << 16) | (chunk->tag[2] << 8) | chunk->tag[3];
}

static inline const char *NTPGStringBlock_get(const NTPGStringBlock *block, u32 index) {
    const u32 *offsets = block->offsets;
    return (const char *)offsets + offsets[index];
}

static inline int NTPG_checkVersion(u8 major, u8 minor) {
    return major == 2 && minor == 0;
}

// Layout_build (0x020b4f00, provisional name): builds the pane tree of a layout from the blocks of its 'NTPG' file
BOOL Layout_build(Page *self, void *holder, NTFileHeader *resource, ResourceAccessor *source) {
    s32 i;
    Pane *parent;
    const NTPGChunk *chunk;
    const NTPGListEntry *entries;
    s32 j;
    Pane *pane;

    if (!NTFileHeader_check(resource, 0x4e545047)) {
        return FALSE;
    }
    {
        u16 major = (resource->version >> 8) & 0xff;
        u16 minor = resource->version & 0xff;
        if (major != 2 || minor != 0) {
            return FALSE;
        }
    }
    PaneCtx ctx = { 0 };
    ctx.source = source;
    parent = NULL;
    pane = NULL;
    chunk = (const NTPGChunk *)((u8 *)resource + resource->headerSize);
    for (i = 0; i < resource->blockCount; i++) {
        s32 tag = NTPGChunk_getTag(chunk);

        switch (tag) {
        case 0x6e617031: // nap1
            ctx.nameBlock = (void *)chunk;
            break;
        case 0x74787031: // txp1
            ctx.textBlock = (void *)chunk;
            break;
        case 0x74786c31: // txl1
            self->resourceCount = ((const NTPGCountChunk *)chunk)->count;
            self->resources = Page_allocPtrArray(holder, self->resourceCount);
            entries = ((const NTPGCountChunk *)chunk)->entries;
            for (j = 0; j < self->resourceCount; j++) {
                self->resources[j] = source->findCommon(0x6e747466,
                    NTPGStringBlock_get((const NTPGStringBlock *)ctx.nameBlock, entries[j].nameIndex));
            }
            ctx.table = (PaneTable *)&self->resourceCount;
            break;
        case 0x70616731: // pag1
            self->width = ((const NTPGPageChunk *)chunk)->width;
            self->height = ((const NTPGPageChunk *)chunk)->height;
            self->backgroundColor = ((const NTPGPageChunk *)chunk)->backgroundColor;
            self->name = NTPGStringBlock_get((const NTPGStringBlock *)ctx.textBlock, ((const NTPGPageChunk *)chunk)->nameIndex);
            break;
        case 0x70616e31: // pan1
        case 0x70696331: // pic1
        case 0x74787431: // txt1
        case 0x776e6431: // wnd1
            pane = Layout_createByTag(self, holder, tag, (void *)chunk, (const LayoutQuad *)&ctx);
            if (self->root == NULL) {
                self->root = pane;
            }
            if (parent != NULL) {
                Pane_appendChild(parent, pane);
            }
            break;
        case 0x70617331: // pas1
            parent = pane;
            Pane_allocChildren(pane, holder, ((const NTPGCountChunk *)chunk)->count);
            break;
        case 0x70616531: // pae1
            pane = parent;
            parent = parent->parent;
            break;
        }
        chunk = (const NTPGChunk *)((u8 *)chunk + chunk->size);
    }
    return TRUE;
}

// Page_allocPtrArray(owner, count) (0x020b51c8, provisional name): allocates count pointers (at least one) from the
// allocator of owner and clears them. Returns NULL when the allocation fails.
void **Page_allocPtrArray(void *owner, s32 count) {
    void **array;
    void **slot;
    u32 i;

    array = (void **)NNS_FndAllocFromAllocator(*(void **)owner, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = NULL;
        }
    }
    return array;
}

// Page_setPaneOffsets(self, arg) (0x020b5214, provisional name): when the pane tree of self exists, calls
// Pane_setOffsetTree with it, arg and a zero position (two halfwords)
void Page_setPaneOffsets(Page *self, void *arg) {
    s16 pos[2];

    if (self->root == NULL) {
        return;
    }
    pos[0] = 0;
    pos[1] = 0;
    Pane_setOffsetTree(self->root, arg, pos);
}

// Page_draw(self, arg) (0x020b523c, provisional name): draws the page into the tile buffer: its background, then its
// panes
void Page_draw(Page *self, void *arg) {
    Page_fillBackground(self, arg);
    if (self->root == NULL) {
        return;
    }
    Pane_visitTree(self->root, arg);
}

// Page_fillBackground(self, buffer) (0x020b5264, provisional name): fills the rows of the buffer above the lower edge of
// self with its tile
void Page_fillBackground(Page *self, const void *arg) {
    const TileBuffer *buffer;
    s16 y;
    u16 *row;
    u16 tile;
    s16 end;
    s16 x;
    buffer = (const TileBuffer *)arg;

    tile = self->backgroundColor | 0x8000;
    end = self->minHeight;
    if (self->height >= end) {
        end = self->height;
    }
    if (buffer->bounds.bottom <= end) {
        end = buffer->bounds.bottom;
    }
    for (y = buffer->bounds.top; y < end; y++) {
        row = TileBuffer_getRow((void *)arg, y);
        for (x = buffer->bounds.left; x < buffer->bounds.right; x++) {
            row[x] = tile;
        }
    }
}

// Page_getBounds(dst, src) (0x020b52f8, provisional name): sets dst to (0, 0, width, height) of the page src
void Page_getBounds(s16 *dst, const Page *src) {
    s16 w;
    s16 h;

    h = src->height;
    w = src->width;
    dst[0] = 0;
    dst[1] = 0;
    dst[2] = w;
    dst[3] = h;
}

// Dispatches on the four-character block tag. Windows also receive the heap stored in the holder's first word.
Pane *Layout_createByTag(void *, void *holder, s32 tag, void *spec, const LayoutQuad *q) {
    switch (tag) {
    case 0x70616e31: // 'pan1'
        return Pane_createByTag(holder, spec, *q);
    case 0x70696331: // 'pic1'
        return Picture_createByTag(holder, spec, *q);
    case 0x74787431: // 'txt1'
        return TextBox_createByTag(holder, spec, *q);
    case 0x776e6431: // 'wnd1'
        return Window_createByTag(holder, *(u32 *)holder, spec, *q);
    }
    return NULL;
}

// The duplicate null checks preserve the original conditional constructor guard after the allocation-success branch.

// Creates a Window from a 'wnd1' block. Returns NULL when the allocation fails.
Pane *Window_createByTag(void *holder, u32 heap, void *spec, LayoutQuad q) {
    Window *window;

    window = (Window *)NNS_FndAllocFromAllocator(*(void **)holder, 0x28);
    if (window == NULL) {
        goto null;
    }
    if (window == NULL) {
        return window;
    }
    return Window_init(window, &heap, (const PaneSpec *)spec, (const PaneCtx *)&q);
null:
    return NULL;
}

// Creates a TextBox from a 'txt1' block. Returns NULL when the allocation fails.
Pane *TextBox_createByTag(void *holder, void *spec, LayoutQuad q) {
    TextBox *textBox;

    textBox = (TextBox *)NNS_FndAllocFromAllocator(*(void **)holder, 0x48);
    if (textBox == NULL) {
        goto null;
    }
    if (textBox == NULL) {
        return textBox;
    }
    return TextBox_init(textBox, spec, (const PaneCtx *)&q);
null:
    return NULL;
}

// Creates a Picture from a 'pic1' block. Returns NULL when the allocation fails.
Pane *Picture_createByTag(void *holder, void *spec, LayoutQuad q) {
    Picture *picture;

    picture = (Picture *)NNS_FndAllocFromAllocator(*(void **)holder, 0x28);
    if (picture == NULL) {
        goto null;
    }
    if (picture == NULL) {
        return picture;
    }
    return Picture_init(picture, (const PaneSpec *)spec, (const PaneCtx *)&q);
null:
    return NULL;
}

// Creates a plain Pane from a 'pan1' block. Returns NULL when the allocation fails.
Pane *Pane_createByTag(void *holder, void *spec, LayoutQuad q) {
    Pane *pane;

    pane = (Pane *)NNS_FndAllocFromAllocator(*(void **)holder, 0x20);
    if (pane == NULL) {
        goto null;
    }
    if (pane == NULL) {
        return pane;
    }
    return Pane_initFromSpec(pane, (const PaneSpec *)spec, &q);
null:
    return NULL;
}
