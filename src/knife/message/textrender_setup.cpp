#include "knife/message/textrender_setup.h"
#include "knife/message/textlength.h"
#include "engine/functions.h"
#include "knife/app/knife_app.h"

// Knife_Message_TextRender_setupFromMsgScrn (0x020a0f24): sets up the text render from a message screen info: copies its parameters, builds the
// canvas for the text area and draws the first character cells of the window into the screen buffer
void Knife_Message_TextRender_setupFromMsgScrn(KnifeTextRender *self, const TextRenderMsgScrn *info) {
    u32 width = (u32)info->widthPx >> 3;
    u32 height = info->heightCells;
    s32 charInfo;

    void *font;

    self->lineHeight = 0x10;
    self->offsetY = 0;
    self->colorMapIndex = info->colorMapIndex;
    self->selectCount = 0;
    self->screenBuffer = info->screenBuffer;
    self->palette = info->palette;
    charInfo = info->charInfo;
    Record_InitTable(&self->canvas, info->charBase, width, height, 4);
    font = KnifeApp_getField20Address(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.source = (TclTextSource *)font;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(info->screenBuffer, width, height, 0, 0, 0x20, charInfo & 0x3ff, charInfo >> 12);
    Knife_Message_TextRender_setup(self);
}

// Knife_Message_TextRender_setupCanvas (0x020a0fec): like setupFromMsgScrn, but the text of the message index is
// measured first (the length analyzer provides the centering values)
void Knife_Message_TextRender_setupCanvas(KnifeTextRender *self, const TextRenderMsgScrn *info, s32 index) {
    s32 charInfo = info->charInfo;
    s32 palette = charInfo >> 12;
    s32 first = charInfo & 0x3ff;
    u32 width;
    u32 height;
    void *font;
    KnifeTextLengthAnalyzer analyzer;

    self->colorMapIndex = info->colorMapIndex;
    self->screenBuffer = info->screenBuffer;
    self->selectCount = 0;
    if (info->centered != 0) {
        Knife_Message_TextRender_setField83(self, 1);
    } else {
        Knife_Message_TextRender_setField83(self, 0);
    }
    self->palette = info->palette;
    Knife_Message_TextLengthAnalyzer_TextLengthAnalyzer(&analyzer);
    KnifeApp_MessageRequest(KnifeApp_getInstance(), index, info->appWork, &analyzer, 0);
    Knife_Message_TextRender_setCenteringParam(self, analyzer.lineIndex, analyzer.counts);
    width = (u32)info->widthPx >> 3;
    height = info->heightCells;
    Record_InitTable(&self->canvas, info->charBase, width, height, 4);
    font = KnifeApp_getField20Address(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.source = (TclTextSource *)font;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(info->screenBuffer, width, height, 0, 0, 0x20, first, palette);
    Knife_Message_TextRender_setup(self);
}
