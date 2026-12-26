#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/tcli_accessor_api.h"

// tcli_accessor: function NNS_G2dTextCanvasInit (0x020b69e4). The signature database calls this 16 byte function TCLi_InitAccessor,
// but the only caller passes the canvas, the font, the character spacing and the line gap: the arguments of the NitroSystem function.

// NNS_G2dTextCanvasInit(self, canvas, font, hSpace, vSpace) (0x020b69e4): stores the canvas, the font, hSpace and vSpace
void NNS_G2dTextCanvasInit(void *self, u32 canvas, u32 font, u32 hSpace, u32 vSpace) {
    u32 *words = (u32 *)self;
    words[0] = canvas;
    words[1] = font;
    words[2] = hSpace;
    words[3] = vSpace;
}
