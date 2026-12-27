#include "engine/functions.h"
#include "global.h"
#include "engine/record_init.h"
#include "knife/message/knife_canvas.h"

// CharCanvas_InitCommon (provisional name): sets up a character canvas: buffer a, width b and height c in cells, d bits per pixel, the
// drawing functions e and the parameter f of the cell layout.
void CharCanvas_InitCommon(u8 *self, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f) {
    NNSG2dCharCanvas *canvas = (NNSG2dCharCanvas *)self;

    canvas->height = c;
    canvas->colorDepth = (u8)d;
    canvas->pBits = (void *)a;
    canvas->width = b;
    canvas->operations = (const NNSG2dCharCanvasOps *)e;
    canvas->rowStride = f;
}
