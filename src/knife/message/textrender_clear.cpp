#include "engine/functions.h"
#include "global.h"
#include "knife/message/message_classes.h"

// Functions in this file (original names from the debug build):
//   TextRenderer::clearCanvas (0x020a58b4)

namespace Knife {
namespace Message {

// TextRenderer::clearCanvas(unsigned char) (0x020a58b4): fills the canvas of the target with the color value
void TextRenderer::clearCanvas(u8 value) {
    NNSG2dCharCanvas *canvas = (NNSG2dCharCanvas *)&target->canvas;

    canvas->operations->clear(canvas, value);
}

}
}
