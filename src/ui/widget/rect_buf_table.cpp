#include "engine/functions.h"
#include "engine/cell_to_oams.h"
#include "engine/oam_ring.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_links.h"
#include "engine/table_entry.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/res_player_pool.h"

// rect_buf_table: function ResPlayerPool_draw (0x020bc2d0), provisional name.

// Table entry returned by ResPlayerPool_getPlayer: the limit at +0x30
typedef struct RectBufTableEntry {
    u8 unk_00[0x30];   // 0x00
    s32 limit;         // 0x30
} RectBufTableEntry;

extern "C" s32 Cursor_GetSpan(void *dst);

// ResPlayerPool_draw(self, index, arg2, arg3) (0x020bc2d0, provisional name): looks up the table entry for index, and if
// it has a limit fills the pair (arg2, arg3) with NNS_G2dMakeCellToOams into the second block, then copies count bytes from
// the second block to the first when count is below the capacity Cursor_GetSpan returns. Returns TRUE when it copied
BOOL ResPlayerPool_draw(ResPlayerPool *self, s32 index, s32 arg2, s32 arg3) {
    RectBufTableEntry *entry;
    s32 pair[2];
    u32 count;
    u32 capacity;
    s32 limit;

    entry = (RectBufTableEntry *)ResPlayerPool_getPlayer((u8 *)self, index);
    if (entry != NULL && entry->limit != 0) {
        limit = entry->limit;
        pair[0] = arg2;
        pair[1] = arg3;
        count = NNS_G2dMakeCellToOams((GXOamAttr *)self->oam, 0x80, (const NNSG2dCellData *)limit, NULL,
                                (const NNSG2dFVec2 *)pair, 0, 0);
        capacity = Cursor_GetSpan(self->oamRing);
        if (count < capacity) {
            OamRing_Push((OamRing *)self->oamRing, (const OamRecord *)self->oam, count);
            return TRUE;
        }
    }
    return FALSE;
}
