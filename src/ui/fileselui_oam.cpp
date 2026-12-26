#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui.h"
#include "engine/oam_ring.h"

// One OAM entry read as words: the fields of UiOamWord, which cannot be used here because knife/message/addoam.h and
// ui/fileselui.h declare fileSelOamSizeTable with different table types
typedef struct OamWord {
    u32 y : 8;
    u32 attr0Mid : 6;
    u32 shape : 2;
    u32 x : 9;
    u32 attr1Mid : 5;
    u32 size : 2;
    u32 attr2;
} OamWord;

// fileSelUIViewCtrl_addOamEntry_0ad9a4 (0x020ad9a4): pushes a group of count OAM entries of the same size when their
// bounding box touches the screen
void fileSelUIViewCtrl_addOamEntry_0ad9a4(FileSelUIViewCtrl *self, const void *entries, s32 count) {
    const OamWord *obj = (const OamWord *)entries;
    OamSizeTable table = fileSelOamSizeTable;
    u32 index = obj->shape * 4 + obj->size;
    const OamSize *sizes = table.entry;
    u32 left = obj->x;
    u32 top = obj->y;
    u32 right = table.entry[index].w + left;
    u32 bottom = sizes[index].h + top;
    s32 i;

    for (i = 1; i < count; i++) {
        if (left > obj[i].x) {
            left = obj[i].x;
        }
        if (right > obj[i].x + table.entry[index].w) {
            right = obj[i].x + table.entry[index].w;
        }
        if (top > obj[i].y) {
            top = obj[i].y;
        }
        if (bottom < obj[i].y + table.entry[index].h) {
            bottom = obj[i].y + table.entry[index].h;
        }
    }
    if ((s32)right < 0) {
        return;
    }
    if ((s32)left >= 0x100 || (s32)top >= 0xc0) {
        return;
    }
    if ((s32)bottom < 0 || count <= 0) {
        return;
    }
    OamRing_Push((OamRing *)self->screenResources, (const OamRecord *)entries, (u16)count);
}
