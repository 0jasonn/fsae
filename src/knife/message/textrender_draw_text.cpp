#include "engine/functions.h"
#include "engine/str_api.h"
#include "engine/codec.h"
#include "knife/message/textrender.h"
#include "ui/widget/ctrl_draw.h"
extern "C" void Knife_Message_TextRender_drawText(KnifeTextRender *self, const char *text, u32 flag) {
    u16 buf[0x100];
    MI_CpuFill(buf, 0, sizeof(buf));
    u32 length = Str_Length((const u8 *)text);
    Codec_BytesToWide(buf, text, length);
    TclLayoutStep step = {0,0};
    TclLayoutDrawer *drawer = (TclLayoutDrawer *)((u8 *)self + 0x1c);
    TclFontRef *font = (TclFontRef *)drawer->source->data;
    switch (font->info->direction) {
    case 0: case 7: step.dx = 1; break;
    case 1: case 2: step.dy = 1; break;
    case 3: case 4: step.dx = -1; break;
    case 5: case 6: step.dy = -1; break;
    }
    TclText_DrawBlock(drawer, 0, 0, 1, 0x209, buf, step);
}

