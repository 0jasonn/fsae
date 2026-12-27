#include "types.h"
#include "engine/functions.h"
#include "ui/widget/pane.h"
#include "ui/widget/ntpg_layout.h"
#include "ui/widget/layout_tag.h"
#include "ui/widget/tile_file_header.h"
#include "ui/lobby_ptrarray_api.h"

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
BOOL Layout_build(NTPGLayout *self, void *holder, NTFileHeader *resource, ResourceAccessor *source) {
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
            self->resources = lobby_allocPtrArray(holder, self->resourceCount);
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
            pane = (Pane *)Layout_createByTag(self, holder, tag, (void *)chunk, (const LayoutQuad *)&ctx);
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
