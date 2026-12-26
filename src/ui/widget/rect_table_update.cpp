#include "engine/functions.h"
#include "engine/bitstream.h"
#include "ui/widget/rect_obj_view.h"
#include "ui/widget/rectobj_link.h"

// View of the RectObj subclass with a table index
typedef struct RectTableRecord {
    RectObjF base;     // 0x00
    s32 unk_1c;
    s32 valueB;        // 0x20
    s32 index;         // 0x24
    u8 useB;           // 0x28
    u8 selected;         // 0x29
} RectTableRecord;

// RectObj_updateTable (0x020bba88): if the object is inside its bounds (RectObj_updateBoundsCheck), works out the
// kind of the object from its flags, then writes its position into the owner's table: the item at +0x24 when set,
// and the value at +0x14 or +0x20 (selected by +0x28).
extern "C" void RectSlot2_updateAndCall(void *selfv, void *ctx, s16 *pos);
void RectSlot2_updateAndCall(void *selfv, void *ctx, s16 *pos) {
    RectTableRecord *self = (RectTableRecord *)selfv;
    s16 localPos[2];
    s32 kind;
    s32 value;

    localPos[0] = pos[0];
    localPos[1] = pos[1];
    if (!RectObj_updateBoundsCheck(&self->base, localPos)) {
        return;
    }
    kind = 0;
    if (self->base.count != 0) {
        kind = 1;
    } else if (!((RectFlagBits *)&self->base.flags)->unk_bit1) {
        if (((RectFlagBits *)&self->base.flags)->hit) {
            kind = 1;
        } else if (self->selected != 0) {
            kind = 3;
        }
    } else {
        kind = 2;
    }
    if (self->useB != 0) {
        value = self->valueB;
    } else {
        value = self->base.slotIndex;
    }
    if (self->index != -1) {
        Table_setValueB(*(u8 **)ctx, self->index, kind);
        RectBufTable_setup(*(struct RectBufTable **)ctx, self->index, self->base.boundX << 12, self->base.boundY << 12);
    }
    Table_setValueB(*(u8 **)ctx, value, kind);
    RectBufTable_setup(*(struct RectBufTable **)ctx, value, self->base.boundX << 12, self->base.boundY << 12);
}
