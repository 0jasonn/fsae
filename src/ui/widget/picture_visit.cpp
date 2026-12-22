#include "engine/functions.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_calc.h"

typedef struct PictureSize {
    s16 w;
    s16 h;
} PictureSize;

static inline void PictureSize_set(PictureSize *size, u16 w, u16 h) {
    size->w = w;
    size->h = h;
}

// Picture_visit(self, buffer) (provisional): visit of Picture. Reads the size of the picture from its item, scales the
// base by the scale record of the item kind and draws the items at the offset of the pane
extern "C" void Picture_visit(Pane *self, void *buffer) {
    PictureSize picture;
    s16 scaled[2];
    s16 ofs[2];
    s16 size[2];
    s16 base[2];
    PaneScaleParam *scale;

    {
        const u16 *data = *(u16 **)self->items;
        PictureSize_set(&picture, data[0], data[1]);
    }
    scale = PaneScale_get(self->itemCount);
    scaled[0] = 0;
    scaled[1] = 0;
    Pane_calcScaledBase(scaled, (const s16 *)&picture, scale);
    base[0] = scaled[0];
    base[1] = scaled[1];
    size[0] = picture.w;
    size[1] = picture.h;
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    func_020b786c(buffer, ofs, size, (u32 **)&self->items, base, scale);
}
