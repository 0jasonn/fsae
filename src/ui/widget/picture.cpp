#include "engine/functions.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_calc.h"

// ntmv::m2d::Picture, a pane that shows one picture of the page's resources.

using ntmv::m2d::PaneClassInfo;

const PaneClassInfo Picture::classInfo(&Pane::classInfo);

// Constructor (0x020b5850): the picture is the entry spec->id of the table of ctx
Picture *Picture_init(Picture *self, const PaneSpec *spec, const PaneCtx *ctx) {
    Pane_init(self, spec, ctx);
    *(void **)self = &_ZTVN4ntmv3m2d7PictureE[2];
    self->source = NULL;
    self->source = &ctx->table->base[spec->id];
    self->kind = spec->count;
    return self;
}

typedef struct PictureSize {
    s16 w;
    s16 h;
} PictureSize;

static inline void PictureSize_set(PictureSize *size, u16 w, u16 h) {
    size->w = w;
    size->h = h;
}

// Draws the picture at the offset of the pane, scaled by the record of its kind (0x020b589c).
void Picture::visit(void *buffer) {
    PictureSize picture;
    s16 scaled[2];
    Point ofs;
    Point size;
    Point base;
    PaneScaleParam *scale;

    {
        const u16 *data = *(u16 **)source;
        PictureSize_set(&picture, data[0], data[1]);
    }
    scale = PaneScale_get(kind);
    scaled[0] = 0;
    scaled[1] = 0;
    Pane_calcScaledBase(scaled, (const s16 *)&picture, scale);
    base.x = scaled[0];
    base.y = scaled[1];
    size.x = picture.w;
    size.y = picture.h;
    ofs.x = ofsX;
    ofs.y = ofsY;
    TileBuffer_blitMapRect(buffer, ofs, size, &source, base, scale);
}

// (0x020b5944)
const PaneClassInfo *Picture::getClassInfo() const {
    return &classInfo;
}
