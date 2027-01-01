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

// Draws the picture at the offset of the pane, scaled by the record of its kind (0x020b589c).
void Picture::visit(void *buffer) {
    Point picture = Picture_getSize(source);
    PaneScaleParam *scale = PaneScale_get(kind);
    Point base(0, 0);

    Pane_calcScaledBase(&base, picture, scale);
    TileBuffer_blitMapRect(buffer, pagePos, picture, &source, base, scale);
}

// (0x020b5944)
const PaneClassInfo *Picture::getClassInfo() const {
    return &classInfo;
}
