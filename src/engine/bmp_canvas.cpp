#include "engine/bmp_canvas.h"

// bmp_canvas: functions BmpCanvas_Clear (0x020b6868), BmpCanvas_ClearArea (0x020b686c), CharCanvas_Init (0x020b6870) and
// BmpCanvas_Init (0x020b6898), provisional names. The first two are slots 1 and 2 of the operations data_020deed4.

// BmpCanvas_Clear: does nothing
void BmpCanvas_Clear(void) {
}

// BmpCanvas_ClearArea: does nothing
void BmpCanvas_ClearArea(void) {
}

// CharCanvas_Init: stores the fields of the canvas
extern "C" void CharCanvas_Init(NNSG2dCharCanvas *canvas, void *pixels, u32 width, u32 height, u32 depth,
                                const NNSG2dCharCanvasOps *operations, const void *clip) {
    canvas->height = height;
    canvas->colorDepth = depth;
    canvas->pBits = pixels;
    canvas->width = width;
    canvas->operations = operations;
    canvas->clip = clip;
}

// BmpCanvas_Init: CharCanvas_Init with the operations of a bitmap canvas
void BmpCanvas_Init(NNSG2dCharCanvas *canvas, void *pixels, u32 width, u32 height, u32 depth, const void *clip) {
    CharCanvas_Init(canvas, pixels, width, height, depth, &data_020deed4, clip);
}
