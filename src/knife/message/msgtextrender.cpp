#include "engine/functions.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "knife/app/knife_app.h"
#include "ui/message.h"
#include "knife/message/msgtextrender.h"
#include "knife/message/icon_canvas.h"
#include "types.h"
#include "knife/message/knife_message_layout.h"
#include "knife/message/knife_message_term.h"

// MessageTextRender, the text renderer of the message window: canvas clearing and set up, getters and setters, the tag
// handlers, the drawing of button and picture icons and the palette changes. The names of setField34, setField35,
// clearField36, getField36 and setSceneInfo are provisional.

namespace Knife {
namespace Message {

// MessageTextRender::clearCanvasLine(long, long, long) (0x020a0508): fills cells of the canvas with a colour
void MessageTextRender::clearCanvasLine(s32 line, s32 lines, s32 color) {
    u32 spread = SpreadColor32(&canvas, color);
    u8 *dst = (u8 *)canvas.pBits + line * canvas.width * Knife_CharBytes(&canvas);
    s32 size = canvas.width * lines * Knife_CharBytes(&canvas);

    MIi_CpuClearFast(spread, dst, size);
}

// MessageTextRender::setField35 (0x020a0564): stores the byte at +0x35
void MessageTextRender::setField35(u8 value) {
    glyphOffsetY = value;
}

// MessageTextRender::setField34 (0x020a056c): stores the byte at +0x34
void MessageTextRender::setField34(u8 value) {
    lineHeight = value;
}

}
}

extern "C" void NNS_G2dCharCanvasInitForBG(void *canvas, void *bits, s32 cellWidth, s32 cellHeight, s32 depth);

// MessageTextRender::initWithCanvas(void*, void*, unsigned short, unsigned long, unsigned long, unsigned long, unsigned long)
// (0x020a0574): sets up the canvas from the pixel size (cells are 8 pixels), links the application field and clears the offset
void Knife_Message_MessageTextRender_initWithCanvas(void *a, void *bits, void *buffer, u16 palette, u32 x, u32 y, u32 width, u32 height) {
    Knife::Message::MessageTextRender *self = (Knife::Message::MessageTextRender *)a;

    NNS_G2dCharCanvasInitForBG(&self->canvas, bits, width >> 3, height >> 3, 4);
    self->drawer.source = KnifeApp_getFont(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(buffer, width >> 3, height >> 3, x >> 3, y >> 3, 0x20, palette & 0x3ff, 0);
    self->buffer = buffer;
    self->offsetX = 0;
    self->offsetY = 0;
}

namespace Knife {
namespace Message {

// MessageTextRender::clearField36 (0x020a0624): clears the byte at +0x36
void MessageTextRender::clearField36(void) {
    textDrawn = 0;
}

// MessageTextRender::getField36 (0x020a0630): reads the byte at +0x36
u8 MessageTextRender::getField36(void) const {
    return textDrawn;
}

// MessageTextRender::setSceneInfo (0x020a0638): stores the scene block pointer at +0x38
void MessageTextRender::setSceneInfo(void *info) {
    sceneInfo = (KNIFE_MSGSYS *)info;
}

}
}

// Knife::Message::MessageTextRender::onReadPlainText(Text const*) (0x020a0640), plain name: draws the first character
// of the text at the current position and advances the position. While the window closes it queues the line changes;
// otherwise a character other than 0x120 plays the sound of the voice once per step.
void Knife_Message_MessageTextRender_onReadPlainText(Knife::Message::MessageTextRender *self, const Knife::Message::Text *text) {
    Knife::Message::Text copy;
    u32 ch;
    NNSG2dFont *font;
    s16 advance;
    KNIFE_MSGSYS *msg;

    copy = *text;
    msg = self->sceneInfo;
    if (msg->savedPalette & 0x80) {
        Knife_palletChange(msg, msg->savedPalette & 0x3f);
        self->sceneInfo->savedPalette = 0;
    }
    ch = copy.readFirstCharacter(0);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->canvas.operations = (const NNSG2dCharCanvasOps *)msgCanvas_opsTable;
    *(u32 *)(msgSelectState + 4) = self->sceneInfo->textColor;
    advance = (s16)NNS_G2dCharCanvasDrawChar(&self->canvas, font, self->offsetX, self->offsetY + (s8)self->glyphOffsetY, 1, (u16)ch);
    self->textDrawn = 1;
    self->offsetX = self->offsetX + advance;
    msg = self->sceneInfo;
    if (msg->openMode == 2) {
        msg->stepTimer = 0x78;
        self->sceneInfo->lineQueue[0] = 0x5e;
        self->sceneInfo->lineQueue[1] = 0x73;
    } else if (ch != 0x120 && msg->voice != 0 && msg->voiceTimer == 0) {
        msg->voiceTimer = 4;
        SoundReq(msgVoiceSoundTable[self->sceneInfo->voice]);
    }
    self->sceneInfo->isCharDrawn = 1;
}

// Starts a new line in the message window: requests the line change that fits the line state, switches to the other
// text line and sets the short wait that follows (none of the request when the box is closing, openMode 2, but the line
// state).
extern "C" void Knife_Message_MessageTextRender_onReadNewLine(Knife::Message::MessageTextRender *self) {
    if (self->sceneInfo->openMode != 2) {
        self->sceneInfo->waitTimer = 2;
    } else {
        self->sceneInfo->lineState = 3;
    }
    switch (self->sceneInfo->lineState) {
    case 0: self->sceneInfo->lineChangeReq = 1; break;
    case 2: self->sceneInfo->subState = 5; break;
    default: self->sceneInfo->subState = 4; break;
    }
    self->sceneInfo->lineState = (self->sceneInfo->lineState ^ 1) | 2;
    self->sceneInfo->isCharDrawn = 0;
    if (self->sceneInfo->noTelopWait != 0) {
        self->sceneInfo->waitTimer = 1;
    }
}

namespace Knife {
namespace Message {

// MessageTextRender::onReadWaitTag(int) (0x020a0814): a wait value of 0xff sets the wait flag, others are stored as the count
void MessageTextRender::onReadWaitTag(int value) {
    if (value == 0xff) {
        sceneInfo->waitFlag = 1;
    } else {
        sceneInfo->waitCount = value;
    }
}

// MessageTextRender::setOffset (0x020a082c): stores the x and y offsets of the text
void MessageTextRender::setOffset(s32 x, s32 y) {
    offsetX = x;
    offsetY = y;
}

// MessageTextRender::onReadAutoTag (0x020a0838): stores the byte at +0xdc of the scene block
void MessageTextRender::onReadAutoTag(u8 value) {
    sceneInfo->stepTimer = value;
}

}
}

// MessageTextRender::onReadSyncTag() (0x020a0844): flags the wait and, unless the scene is in mode 2, turns a waiting
// sync into wait mode 6
void Knife_Message_MessageTextRender_onReadSyncTag(Knife::Message::MessageTextRender *self) {
    self->sceneInfo->waitFlag = 1;
    if (self->sceneInfo->openMode != 2 && msgSelectState[0] == 1) {
        self->sceneInfo->subState = 6;
        msgSelectState[8] = msgSelectState[0] = 2;
    } else {
        self->sceneInfo->subState = 2;
    }
}

// MessageTextRender::onReadNextTag() (0x020a0898): an empty tag handler (named after its vtable slot, the debug build
// has no name)
void Knife_Message_MessageTextRender_onReadNextTag(void *a) {
}

// The select-tag state (0x0217d350, +4 is read as msgGlyphColorMapIndex elsewhere) and the choice block of the message box
// (0x0217d358). They are defined here: the ROM addresses them through one base register and has two literal pool
// entries for msgSelectState.
u8 msgSelectState[8];
u8 msgChoiceBlock[0x14];

namespace Knife {
namespace Message {

// MessageTextRender::onReadSelectTag() (0x020a089c): clears the choice state once and marks a choice as pending
void MessageTextRender::onReadSelectTag(void) {
    if (msgSelectState[0] == 1) {
        return;
    }
    MIi_CpuClearFast(0, msgSelectState, 4);
    MIi_CpuClearFast(0, msgChoiceBlock, 0x14);
    msgSelectState[0] = 1;
    msgChoiceBlock[0] = 1;
}

// MessageTextRender::onReadTextSETag(Voice) (0x020a08f0): stores the voice of the speech tag (voices 0 to 3 only)
void MessageTextRender::onReadTextSETag(Voice voice) {
    switch (voice) {
    case VOICE_0:
    case VOICE_1:
    case VOICE_2:
    case VOICE_3:
        sceneInfo->voice = voice;
        break;
    }
}

}
}

// Copies the pixels [srcX, endX) of one 4bpp tile row to dstX onwards and leaves the pixels alone where the source is 0.
static inline void copyRowNotZero(u8 *src, u8 *dst, u32 srcX, u32 dstX, s32 endX) {
    if (srcX < endX) {
        for (; srcX < endX; dstX++, srcX++) {
            u8 pixels = src[srcX >> 1];
            u32 old = dst[dstX >> 1];
            s32 color = (srcX & 1) ? (pixels >> 4) & 0xf : pixels & 0xf;
            if (color != 0) {
                if (dstX & 1) {
                    pixels = (old & 0xf) | (color << 4);
                } else {
                    pixels = (old & 0xf0) | color;
                }
                dst[dstX >> 1] = pixels;
            }
        }
    }
}

// CopyNotZero (0x020a0918): draws a 4bpp tile shifted right by leftCol pixels over two neighbouring tiles; colour 0 is
// transparent. The row offset and the size are not used.
void CopyNotZero(int leftCol, int rowOffset, u8 *srcTile, u8 *dstTile, u16 size) {
    u8 count = 8 - leftCol;
    for (u32 row = 0; row < 8; row++) {
        copyRowNotZero(&srcTile[row * 4], &dstTile[row * 4], 0, leftCol, count);
    }
    if (leftCol != 0) {
        u8 *nextTile = dstTile + 0x20;
        for (u32 row = 0; row < 8; row++) {
            copyRowNotZero(&srcTile[row * 4], &nextTile[row * 4], (u8)(8 - leftCol), 0, 8);
        }
    }
}

// IconToCanvas (0x020a0a18), plain name from the debug build: draws a 16x16 icon (four 8x8 tiles, 0x20 bytes each, in the
// order top left, top right, bottom left, bottom right) into the canvas at (x, y), merging only the nonzero pixels
void IconToCanvas(u8 *icon, const NNSG2dCharCanvas *canvas, int x, int y) {
    int outX;
    int outY;
    u8 *base;

    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x, y, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x + 8, y, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x40, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x, y + 8, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x20, base, 0x20);
    }
    base = (u8 *)getCanvasBase(&outX, &outY, canvas, x + 8, y + 8, 8, 0x10);
    if (base != NULL) {
        CopyNotZero(outX, outY, icon + 0x60, base, 0x20);
    }
}

// Knife::Message::MessageTextRender::onReadPictTag(Pictogram) (0x020a0b64), plain name: pictogram 0x1c switches the frame
// off; the others set the palette of the window and draw the icon at the current position
void Knife_Message_MessageTextRender_onReadPictTag(Knife::Message::MessageTextRender *self, s32 pictogram) {
    MsgPictogramTable table = msgPictogramIconTable;
    u16 packed = table.entry[pictogram];
    u16 cell;
    BOOL alt;
    u8 *sheet;
    KNIFE_MSGSYS *msg;

    if (pictogram == 0x1c) {
        Knife_msgFrameDma(self->sceneInfo, 0);
        return;
    }
    cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    msg = self->sceneInfo;
    msg->savedPalette = msg->palletBits | 0x80;
    Knife_palletChange(self->sceneInfo, (u8)(((cell & 0xf000) >> 8) | 0x81));
    self->sceneInfo->isCharDrawn = 0;
    alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &self->canvas, self->offsetX, self->offsetY + (s8)self->glyphOffsetY);
    self->offsetX = self->offsetX + 0x10;
}

// Knife::Message::MessageTextRender::onReadButtonTag(Button) (0x020a0c90), plain name: sets the window palette and draws the
// icon of the button (buttons 3 and 4 use fixed cells)
void Knife_Message_MessageTextRender_onReadButtonTag(Knife::Message::MessageTextRender *self, s32 button) {
    MsgButtonTable table = msgButtonIconTable;
    u16 packed = table.entry[button];
    u16 cell;
    BOOL alt;
    u8 *sheet;
    KNIFE_MSGSYS *msg;

    cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    msg = self->sceneInfo;
    msg->savedPalette = msg->palletBits | 0x80;
    Knife_palletChange(self->sceneInfo, (u8)(((cell & 0xf000) >> 8) | 0x81));
    self->sceneInfo->isCharDrawn = 0;
    alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    if (button == 3) {
        cell = 0x21;
    }
    if (button == 4) {
        cell = 0x22;
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &self->canvas, self->offsetX, self->offsetY + (s8)self->glyphOffsetY);
    self->offsetX = self->offsetX + 0x10;
}

namespace Knife {
namespace Message {

// MessageTextRender::onReadBlankTag(int) (0x020a0dac): moves the text x position by a blank of value pixels
void MessageTextRender::onReadBlankTag(int value) {
    offsetX = offsetX + (s16)value;
}

}
}

// The empty tag handlers (center, right, size and the two ruby tags below) have no name in the debug build
void Knife_Message_MessageTextRender_onReadCenterTag(void) {
}

// Empty: the right alignment tag has no effect in the message window.
void Knife_Message_MessageTextRender_onReadRightTag(void) {
}

// Empty: the size tag has no effect in the message window.
void Knife_Message_MessageTextRender_onReadSizeTag(void) {
}

// onReadColorTag is not declared as a method in knife/message/knife_message.h, so it is written with C linkage taking
// the object first.

using Knife::Message::MessageTextRender;

// MessageTextRender::onReadColorTag(ColorType) (0x020a0dcc): clears the colour reset flag and sets the palette of the
// colour given by the two tables
extern "C" void Knife_Message_MessageTextRender_onReadColorTag(MessageTextRender *self, s32 colorType);
void Knife_Message_MessageTextRender_onReadColorTag(MessageTextRender *self, s32 colorType) {
    u8 index;
    u8 palette;

    index = msgColorTypeIndexTable[colorType];
    palette = msgColorPaletteTable[index];
    self->sceneInfo->savedPalette = 0;
    Knife_Message_MessageTextRender_changePalette(self, palette);
}

// MessageTextRender::changePalette (0x020a0dfc): sets the palette bits of the scene; a change of the upper bits moves the pen
// to the next cell. The rest of the row (two cell rows) gets the new palette.
void Knife_Message_MessageTextRender_changePalette(MessageTextRender *self, u8 palette) {
    u8 cellPalette;
    KNIFE_MSGSYS *msg;
    u8 *base;
    s16 count;
    u8 *cell;
    u8 column;

    if ((self->sceneInfo->palletBits & 0x30) != (palette & 0x70)) {
        self->sceneInfo->palletBits = palette & 0x3f;
        if (self->offsetX - self->sceneInfo->isCharDrawn > 0) {
            self->offsetX = (self->offsetX + 7) & 0xf8;
        }
    } else {
        self->sceneInfo->palletBits = palette & 0x3f;
    }
    self->sceneInfo->textColor = palette & 0x0f;
    column = self->offsetX / 8;
    count = 0x1e - column;
    msg = self->sceneInfo;
    if (msg->openMode == 2) {
        base = msg->cellRows[0];
    } else {
        base = msg->cellRows[msg->lineIndex << 1];
    }
    cell = base + column;
    if (count < 0) {
        count = 0;
    }
    if (count-- != 0) {
        cellPalette = palette & 0x30;
        do {
            cell[0] = cell[0x1e] = cellPalette;
            cell++;
        } while (count-- != 0);
    }
}

// Empty: the message window does not draw ruby text.
void Knife_Message_MessageTextRender_onReadRubyBeginTag(void) {
}

// Empty: the message window does not draw ruby text.
void Knife_Message_MessageTextRender_onReadRubyEndTag(void) {
}

// MessageTextRender::onTerminate() (0x020a0edc): ends the message, a waiting message is closed in two steps
void Knife_Message_MessageTextRender_onTerminate(void *a) {
    Knife::Message::MessageTextRender *self = (Knife::Message::MessageTextRender *)a;
    KNIFE_MSGSYS *scene = self->sceneInfo;

    if (scene->openMode != 2 && msgSelectState[0] == 1) { scene->subState = 6; msgSelectState[8] = msgSelectState[0] = 2; } else scene->subState = 2;
}
