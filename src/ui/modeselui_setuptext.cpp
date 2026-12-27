#include "ui/setuptext.h"
#include "knife/app/knife_app.h"
#include "ui/fileselui.h"
#include "ui/fileselui_view.h"


// modeSelUIView::setupTextRender() (0x020a9ce0): centres the common text (message 0x84f) on the two option targets,
// registers the targets with the text renderer and sends the cell buffer to the BG
void modeSelUIView_setupTextRender(ModeSelUIView *self) {
    u32 i;
    s32 width;
    s32 half;
    UIViewTextTarget *target;
    u8 **cellBufferRef;

    Knife_Message_CleanupTextRenderer();
    width = knife_GetFontStrWidth_04c2e0(0x84f, 0, &KnifeApp_getInstance()->screenTokenizer);
    half = (0x100 - width) / 2;
    cellBufferRef = &fileSelBuffers.cells;
    for (i = 0; i < 2; i++) {
        target = &viewTextTargets[i];
        target->msgId = 0x84f;
        target->column = half / 8;
        target->offsetX = half % 8;
        target->row = i * 6 + 5;
        target->offsetY = 2;
        target->height = 0xe;
        target->cellBase = *cellBufferRef + target->cellIndex * 0x20;
    }
    viewTextSceneInfo.objBuffers[1] = fileSelCtrl.bg1ScreenBuffer;
    Knife::Message::SetupTextRenderer(&viewTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      (Knife::Message::IExTextGetter *)(KnifeTextProvider *)(fileSelUIView *)self->base.parent);
    DC_FlushRange(*cellBufferRef + 0x6400, 0xa80);
    subTaskSendBgChar(1, *cellBufferRef + 0x6400, 0x6400, 0xa80);
}
