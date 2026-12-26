#include "engine/functions.h"
#include "knife/message/textrender_screen.h"
#include "knife/message/message_classes.h"
#include "knife/message/textrender_screenaddr.h"
#include "engine/tilemap_fill.h"
#include "sdk/os/os_terminate.h"

namespace Knife {
namespace Message {

// renderBGText (0x020a55d0): draws the text canvas onto a background: fills sequential tile numbers, or copies the
// screen data for the two other screen kinds.
s32 TextRenderer::renderBGText(const RenderTarget *target) {
    s32 isBg;
    s32 kind;
    void *buffer;
    s32 x;
    s32 width;
    void *screen;
    s32 y;
    s32 bgMode;
    s32 index;
    isBg = target->mode < 10;
    index = target->mode % 10;
    x = target->cellX;
    y = target->cellY;
    bgMode = Knife_Message_TextRenderer_getBgMode(isBg);
    kind = Knife_Message_TextRenderer_getTableValue(index, bgMode);
    width = Knife_Message_TextRenderer_getScreenWidth(isBg, index);
    buffer = Knife_Message_TextRenderer_getScreenBuffer(this, isBg, index);
    screen = Knife_Message_TextRenderer_getScreenAddress(this, isBg, index, bgMode, x, y);

    if (kind == 0) {
        TileMap_FillSequential(buffer, target->widthCells, target->heightCells, target->cellX, target->cellY, width / 8, target->charOffset,
                               target->extra);
        return 1;
    } else if (kind == 1) {
        TileMap_FillSequential8(screen, target->widthCells, target->heightCells, width / 8, target->charOffset);
        return 1;
    } else if (kind == 2) {
        TileMap_FillSequentialLinear((u16 *)screen, target->widthCells, target->heightCells, width / 8, target->charOffset, target->extra);
        return 1;
    }
    OS_Terminate();
    return 0;
}

}
}
