#include "ui/setuptext.h"
#include "game/fs_api.h"
#include "knife/app/knife_app.h"

// fileSelUIView::setupTextRender() (0x020a777c): lays out the three save slot texts. A slot with a save uses the file
// name text, an empty one the common text (message 0x84f) centred on the screen; then the targets are registered with
// the text renderer and the cell buffer is sent to the BG
void fileSelUIView_setupTextRender(FileSelUIView *self) {
    s32 width;
    s32 half;
    u32 i;
    UIViewTextTarget *target;
    u8 *getter;
    s32 column;
    u8 **cellBufferRef;

    Knife_Message_CleanupTextRenderer();
    width = knife_GetFontStrWidth_04c2e0(0x84f, 0, &KnifeApp_getInstance()->screenTokenizer);
    half = (0x100 - width) / 2;
    column = half / 8;
    cellBufferRef = &fileSelBuffers.cells;
    for (i = 0; i < 3; i++) {
        target = &viewTextTargets[i];
        if (fsFileCheck(i)) {
            target->msgId = 0x2328 + i;
            target->column = 8;
            target->offsetX = 0;
            target->row = i * 6 + 4;
            target->offsetY = 3;
            target->height = 0xb;
        } else {
            target->msgId = 0x84f;
            target->column = column;
            target->offsetX = half % 8;
            target->row = i * 6 + 5;
            target->offsetY = 2;
            target->height = 0xe;
        }
        target->cellBase = *cellBufferRef + target->cellIndex * 0x20;
    }
    *(s32 *)(viewTextSceneInfo + 0x38) = *(s32 *)(data_021806f0 + 0x6ac);
    getter = (u8 *)self;
    if (getter != NULL) {
        getter += 0x30;
    }
    Knife::Message::SetupTextRenderer((const Knife::Message::TextRenderSceneInfo *)viewTextSceneInfo,
                                      (Knife::Message::Language)KnifeApp_getCurrentLanguage(KnifeApp_getInstance()),
                                      (Knife::Message::IExTextGetter *)getter);
    DC_FlushRange(*cellBufferRef + 0x6400, 0xa80);
    subTaskSendBgChar(1, *cellBufferRef + 0x6400, 0x6400, 0xa80);
}
