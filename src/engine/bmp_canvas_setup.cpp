#include "types.h"
#include "engine/bmp_canvas.h"
#include "engine/level_table_api.h"
#include "engine/tcli_accessor_api.h"

// The fields of TextBoxPane (ui/widget/text_box_pane.h) that this function reads
struct CanvasOwnerView {
    u8 unknown[0x2c];
    u16 fontSize;
    s16 lineGap;
    s16 charSpacing;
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
    void **fonts; // large, normal, small
    u32 unknown1c;
    u8 unknown20;
};

// The name TextBox_initCanvas is provisional.
extern "C" void TextBox_initCanvas(CanvasOwnerView *owner, void *accessor, NNSG2dCharCanvas *canvas, const CanvasInfoView *info) {
    BmpCanvas_Init(canvas, info->pixels, info->width, info->height, 0x10, &info->clip);
    void *font = DrawInfo_getFont((void *)info, owner->fontSize);
    NNS_G2dTextCanvasInit(accessor, (u32)canvas, (u32)font, owner->charSpacing, owner->lineGap);
}
