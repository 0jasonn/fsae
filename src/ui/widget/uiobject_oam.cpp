#include "engine/functions.h"
#include "global.h"
#include "knife/message/addoam.h"
#include "ui/oam_entry.h"
#include "engine/cell_to_oams.h"
#include "engine/oam_ring.h"

// addOamUiObj (0x020ac8b4): renders the cell animation of a UIObject into the OAM buffer (oam entries, size = buffer
// size), applies the object priority, works out the bounding box of the entries and pushes them to the OAM ring unless
// the box is off screen. Returns the number of entries.
u32 addOamUiObj(GXOamAttr *oam, u32 size, UIObject *obj) {
    u32 count;

    if (obj->unk_02[1] == 0) {
        return 0;
    }
    if (obj->unk_02[2] != 0 && obj->frameCounter < 0x3c) {
        return 0;
    }
    count = NNS_G2dMakeCellToOams(oam, (u16)size, *(const NNSG2dCellData **)((u8 *)obj->cellPlayer + 0x30), NULL,
                            (const NNSG2dFVec2 *)&obj->pos.x, 0, 0);
    for (s32 i = 0; i < (s32)count; i++) {
        GXOamAttr *entry = &oam[i];
        entry->attr2 = (entry->attr2 & ~0xc00) | (obj->priority << 10);
    }
    UiOamSizeTable table = uiObject_oamSizeTable;
    const UiOamWord *first = (const UiOamWord *)oam;
    u32 index = first->shape * 4 + first->size;
    const UiOamSize *sizes = table.entry;
    s32 left = first->x;
    s32 top = first->y;
    s32 right = table.entry[index].w + left;
    s32 bottom = sizes[index].h + top;

    for (s32 i = 1; i < (s32)count; i++) {
        if (left > ((const UiOamWord *)&oam[i])->x) {
            left = ((const UiOamWord *)&oam[i])->x;
        }
        if (right > ((const UiOamWord *)&oam[i])->x + table.entry[index].w) {
            right = ((const UiOamWord *)&oam[i])->x + table.entry[index].w;
        }
        if (top > ((const UiOamWord *)&oam[i])->y) {
            top = ((const UiOamWord *)&oam[i])->y;
        }
        if (bottom < ((const UiOamWord *)&oam[i])->y + table.entry[index].h) {
            bottom = ((const UiOamWord *)&oam[i])->y + table.entry[index].h;
        }
    }
    if (right < 0 || left >= 0x100) {
        return 0;
    }
    top = top % 256;
    bottom = bottom % 256;
    if (top >= 0xc0 && top <= 0xff && right >= 0xc0 && bottom <= 0xff) {
        return 0;
    }
    if (obj->pos.y >> 12 > 0xc0) {
        if (bottom < 0xc0) {
            return 0;
        }
    }
    if (count != 0) {
        OamRing_Push((OamRing *)&screenResources, (const OamRecord *)oam, (s32)count);
    }
    return count;
}
