#include "types.h"
#include "engine/bmp_canvas.h"
#include "engine/level_table_api.h"
#include "engine/tcli_accessor_api.h"

struct CanvasOwnerView {
    u8 unknown[0x2c];
    u16 level;
    s16 x;
    s16 y;
};
struct Bounds16 {
    s16 left, top, right, bottom;
};
struct CanvasInfoView {
    Bounds16 unknownBounds;
    Bounds16 clip;
    u16 *pixels;
    s16 width;
    s16 height;
    void **levelTable;
    u32 unknown1c;
    u8 unknown20;
};

// The name TextBox_initCanvas is provisional.
extern "C" void TextBox_initCanvas(CanvasOwnerView *owner, void *accessor, NNSG2dCharCanvas *canvas, const CanvasInfoView *info) {
    BmpCanvas_Init(canvas, info->pixels, info->width, info->height, 0x10, &info->clip);
    void *entry = Level_getEntry((void *)info, owner->level);
    TCLi_InitAccessor(accessor, (u32)canvas, (u32)entry, owner->y, owner->x);
}
