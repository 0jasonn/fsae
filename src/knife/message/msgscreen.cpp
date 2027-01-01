#include "knife/comm/msgscrn.h"
#include "knife/message/knife_message.h"
#include "knife/app/knife_app.h"

// Colour remap tables of text pixels: 16 entries for the low nibble, then 16 for the high nibble.
static const u8 textColorMap5[] = {
    0x0f, 0x01, 0x02, 0x0b, 0x0c, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0xb0, 0xc0, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};
static const u8 textColorMap1[] = {
    0x0f, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};
static const u8 textColorMap2[] = {
    0x0f, 0x01, 0x02, 0x08, 0x09, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x80, 0x90, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};
static const u8 textColorMap3[] = {
    0x0f, 0x01, 0x02, 0x0d, 0x0e, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0xd0, 0xe0, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};
static const u8 textColorMap4[] = {
    0x0f, 0x01, 0x02, 0x05, 0x0e, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0xf0, 0x10, 0x20, 0x50, 0xe0, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0,
};
static const u8 textColorMap0[] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x00,
    0x00, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0x00,
};

// Fill of a dialog for every palette selection: the low nibble is the palette, the low byte the fill byte of the frame.
static const u32 msgFramePalette[] = {
    0x00000000, 0x11111111, 0x22222222, 0x33333333, 0x44444444, 0x55555555, 0x66666666, 0x77777777,
    0x88888888, 0x99999999, 0xaaaaaaaa, 0xbbbbbbbb, 0xcccccccc, 0xdddddddd, 0xeeeeeeee, 0xffffffff,
};

const char *dialogText = NULL; // text of the current dialog

// No code reads the three tables below.
u32 dialogResIds[] = {444, 444, 444, 445, 446};
u32 dialogResFlags[] = {0x4000, 0, 0x4000, 0, 0};
const u8 *textColorMaps[13] = {textColorMap0, textColorMap1, textColorMap2, textColorMap3, textColorMap4, textColorMap5};

// knife_MakeMsgScreen(unsigned short, Knife::Message::KNIFE_MSGSCRN const*) (0x0204c4bc): builds the frame and the text of a
// message dialog from a message screen description. With a frame the frame graphics are copied, the text is measured and
// the frame and its fill are written into the tile map; the text is then requested for the message index (or drawn from
// the dialog text when the index is 0). Returns the size in cells (columns << 16 | rows) of a framed dialog.
u32 knife_MakeMsgScreen(u16 msgId, const void *src) {
    KnifeMsgScrn scrn;
    s32 rows;
    KnifeApp *app;
    s32 j;
    s32 w;
    s32 resSize;
    u16 count;
    u16 *row;
    u16 *dst;
    u16 attr;
    s32 cols;
    u8 lines;
    s32 textCols;
    u8 *res;

    MIi_CpuCopy32(src, &scrn, 0x38);
    rows = cols = 0;
    if (scrn.styleFlags & 1) {
        res = (u8 *)KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &resSize, 0x1b6);
        MIi_CpuCopyFast(res + ((u32)((scrn.styleFlags & 0xe) * resSize) >> 1), scrn.charBase, 0xa0);
        MI_CpuFill(scrn.charBase + 0xa0, (u8)msgFramePalette[scrn.paletteSel], 0x20);
        scrn.charBase += 0xc0;
        w = knife_GetFontStrWidth_04c2e0(msgId, 1, scrn.appWork);
        lines = w >> 16;
        textCols = scrn.textCols;
        rows = (w >> 24) * scrn.lineHeight + (lines << 1);
        if (textCols == 0) {
            textCols = (u16)w;
        }
        scrn.heightCells = rows;
        if (scrn.widthPx < textCols) {
            textCols = scrn.widthPx;
        }
        cols = (textCols + 7) / 8;
        if (!(scrn.layoutFlags & 8)) {
            if (scrn.layoutFlags & 0x10) {
                scrn.screenBuffer += 0x180 - (((rows + 2) / 2) << 5);
            } else if (scrn.layoutFlags & 0x20) {
                scrn.screenBuffer += 0x300 - ((rows + 2) << 5);
            }
        }
        dst = scrn.screenBuffer;
        if (!(scrn.layoutFlags & 1)) {
            scrn.screenBuffer = dst + 1;
        } else {
            cols = (cols + 1) & 0xfe;
            row = dst - (cols / 2 + 1);
            dst = row + 0x10;
            scrn.screenBuffer += 0x10;
        }
        attr = (scrn.charInfo & 0x3ff) | ((scrn.styleFlags & 0xf0) << 8);
        scrn.screenBuffer += 0x20;
        MessageFrameDisp(dst, cols, rows, attr);
        dst += 1;
        count = rows;
        while (count-- != 0) {
            dst += 0x20;
            row = dst;
            j = cols;
            while (j-- > 0) {
                *row++ = attr + 5;
            }
        }
        scrn.charInfo += 6;
    }
    if (msgId != 0) {
        if (scrn.layoutFlags & 1) {
            knife_GetFontStrWidth_04c2e0(msgId, 0, scrn.appWork);
            scrn.screenBuffer -= cols / 2;
            scrn.widthPx = cols << 3;
        }
        Knife_Message_TextRender_setOffsetY(&KnifeApp_getInstance()->textRender, 2);
        Knife_Message_TextRender_setLineHeight(&KnifeApp_getInstance()->textRender, 0x10);
        Knife_Message_TextRender_setupCanvas(&KnifeApp_getInstance()->textRender, (const TextRenderMsgScrn *)&scrn, msgId);
        {
            u32 pal = msgFramePalette[scrn.paletteSel] & 0xf;
            Knife::Message::TextRender *render = &KnifeApp_getInstance()->textRender;
            render->canvas.operations->clear(&render->canvas, pal);
        }
        app = KnifeApp_getInstance();
        KnifeApp_MessageRequest(KnifeApp_getInstance(), msgId, scrn.appWork, &app->textRender, scrn.requestFlags);
    } else {
        if (scrn.layoutFlags & 1) {
            s16 chars = (knife_GetFontStrWidth_04c34c(dialogText, 1) + 7) / 8;
            scrn.screenBuffer -= (chars + 1) / 2;
            scrn.widthPx = chars << 3;
            scrn.heightCells = (scrn.lineHeight + 1) << 1;
        }
        Knife_Message_TextRender_setupFromMsgScrn(&KnifeApp_getInstance()->textRender, (const TextRenderMsgScrn *)&scrn);
        Knife_Message_TextRender_drawText(&KnifeApp_getInstance()->textRender, dialogText, ((const KnifeMsgScrn *)src)->layoutFlags & 1);
    }
    if (scrn.styleFlags & 1) {
        return ((u32)(u16)cols << 16) | (u16)rows;
    }
    return 0;
}
