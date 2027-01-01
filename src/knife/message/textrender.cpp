// textlength.h comes first: the order of the classes is the order of their inline handlers and vtables in the ROM
#include "knife/message/textlength.h"
#include "knife/message/textrender_setup.h"
#include "engine/functions.h"
#include "knife/app/knife_app.h"
#include "global.h"
#include "knife/message/knife_message.h"
#include "knife/message/textrender.h"
#include "knife/message/icon_canvas.h"
#include "knife/message/knife_glyph_draw.h"
#include "engine/player.h"
#include "engine/str_api.h"
#include "engine/codec.h"
#include "ui/widget/ctrl_draw.h"
#include "knife/message/knifeinfo_api.h"
#include "ui/message.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/text_box_api.h"
#include "ui/messageselect_api.h"
#include "knife/message/seldialog.h"
#include "engine/local_player_index.h"
#include "game/clamp_api.h"
#include "game/keyread.h"
#include "knife/message/selectiondialog.h"
#include "engine/message_request.h"
#include "ui/msgwin.h"

// TextRender, the renderer that draws a message into a text area: set up from a message screen info, the tag handlers
// (many are empty), the centring values and the canvas clear. Then KnifeInfoGetter, which gives the tags their variables,
// TextLengthAnalyzer, which measures a text, MessageSelect, the choice list, and selectionDialog, the window with choices.

using namespace Knife::Message;

// Pictogram table: one entry per pictogram, the glyph cell index packed in the low and high bits
typedef struct PictogramTable {
    u16 entry[0x1f];
} PictogramTable;

// Button table: one entry per button (same packing as the pictogram table)
typedef struct ButtonTable {
    u16 entry[14];
} ButtonTable;

// Fill word of the dialog for each palette selection
typedef struct SelDialogCharTable {
    u32 v[16];
} SelDialogCharTable;

extern u8 msgGlyphColorMapIndex[]; // word the plain text stores the flag byte into

// Drawing functions of the canvas
static const NNSG2dCharCanvasOps textRenderCanvas_ops = {Knife_DrawGlyphLine, Knife_ClearContinuous,
                                                         Knife_ClearAreaLine};

// Knife_Message_TextRender_setupFromMsgScrn (0x020a0f24): sets up the text render from a message screen info: copies
// its parameters, builds the canvas for the text area and draws the first character cells of the window into the screen
// buffer
void Knife_Message_TextRender_setupFromMsgScrn(TextRender *self, const TextRenderMsgScrn *info) {
    u32 width = (u32)info->widthPx >> 3;
    u32 height = info->heightCells;
    s32 charInfo;

    NNSG2dFont *font;

    self->lineHeight = 0x10;
    self->offsetY = 0;
    self->colorMapIndex = info->colorMapIndex;
    self->selectCount = 0;
    self->screenBuffer = info->screenBuffer;
    self->palette = info->palette;
    charInfo = info->charInfo;
    NNS_G2dCharCanvasInitForBG(&self->canvas, info->charBase, width, height, 4);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.source = font;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(info->screenBuffer, width, height, 0, 0, 0x20, charInfo & 0x3ff, charInfo >> 12);
    Knife_Message_TextRender_setup(self);
}

// Knife_Message_TextRender_setupCanvas (0x020a0fec): like setupFromMsgScrn, but the text of the message index is
// measured first (the length analyzer provides the centering values)
void Knife_Message_TextRender_setupCanvas(TextRender *self, const TextRenderMsgScrn *info, s32 index) {
    s32 charInfo = info->charInfo;
    s32 palette = charInfo >> 12;
    s32 first = charInfo & 0x3ff;
    u32 width;
    u32 height;
    NNSG2dFont *font;

    self->colorMapIndex = info->colorMapIndex;
    self->screenBuffer = info->screenBuffer;
    self->selectCount = 0;
    if (info->centered != 0) {
        Knife_Message_TextRender_setCentered(self, 1);
    } else {
        Knife_Message_TextRender_setCentered(self, 0);
    }
    self->palette = info->palette;
    TextLengthAnalyzer analyzer;
    KnifeApp_MessageRequest(KnifeApp_getInstance(), index, info->appWork, &analyzer, 0);
    Knife_Message_TextRender_setCenteringParam(self, analyzer.lineIndex, analyzer.counts);
    width = (u32)info->widthPx >> 3;
    height = info->heightCells;
    NNS_G2dCharCanvasInitForBG(&self->canvas, info->charBase, width, height, 4);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    self->drawer.renderer = &self->canvas;
    self->drawer.source = font;
    self->drawer.charSpacing = 1;
    self->drawer.lineSpacing = 1;
    TileMap_FillSequential(info->screenBuffer, width, height, 0, 0, 0x20, first, palette);
    Knife_Message_TextRender_setup(self);
}

// Sets the y offset of the text, used for the start position and added to the icons.
void Knife_Message_TextRender_setOffsetY(TextRender *self, u8 value) {
    self->offsetY = value;
}

// Sets the number of pixels that a new line moves down.
void Knife_Message_TextRender_setLineHeight(TextRender *self, u8 value) {
    self->lineHeight = value;
}

// Draws a byte string from the top left of the canvas: converts it to wide characters and lays them out in the writing
// direction of the font. flag is not used.
extern "C" void Knife_Message_TextRender_drawText(TextRender *self, const char *text, u32 flag) {
    u16 buf[0x100];
    MI_CpuFill(buf, 0, sizeof(buf));
    u32 length = Str_Length((const u8 *)text);
    Codec_BytesToWide(buf, text, length);
    TclLayoutStep step = {0,0};
    TclLayoutDrawer *drawer = &self->drawer;
    TclFontRef *font = (TclFontRef *)drawer->source->data;
    switch (font->info->direction) {
    case 0: case 7: step.dx = 1; break;
    case 1: case 2: step.dy = 1; break;
    case 3: case 4: step.dx = -1; break;
    case 5: case 6: step.dy = -1; break;
    }
    TextCanvas_DrawText(drawer, 0, 0, 1, 0x209, buf, step);
}

// TextRender::setup() (0x020a11fc): resets the centre index and computes the start x from the centring value
void Knife_Message_TextRender_setup(void *a) {
    TextRender *self = (TextRender *)a;

    self->centerIndex = 0;
    self->textDrawn = 0;
    if (self->centered == 0) {
        self->startX = 0;
    } else {
        self->startX = (((s32)self->canvas.width << 3) - self->centering[self->centerIndex]) / 2;
    }
    self->posY = self->offsetY;
}

// Draws the first character of the run at the current position in the current colour map and advances past it.
void TextRender::onReadPlainText(const Text *text) {
    const Text *src = (const Text *)text;
    Text copy;
    s32 ch;
    NNSG2dFont *font;
    s16 advance;

    copy = *src;
    ch = copy.readFirstCharacter(0);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    canvas.operations = &textRenderCanvas_ops;
    *(u32 *)msgGlyphColorMapIndex = colorMapIndex;
    advance = (s16)NNS_G2dCharCanvasDrawChar(&canvas, font, startX, posY, 1, (u16)ch);
    textDrawn = 1;
    startX = startX + advance;
}

// Advance to the next line and recalculate its horizontal starting position.
void TextRender::onReadNewLine(void) {
    centerIndex++;
    if (centered == 0) {
        startX = 0;
    } else {
        startX = ((s32)canvas.width * 8 - centering[centerIndex]) / 2;
    }
    posY = posY + lineHeight;
}

// The empty tag handlers have no name in the debug build
void TextRender::onReadWaitTag(int value) {
}

// Empty: the auto advance tag has no effect in TextRender.
void TextRender::onReadAutoTag(int value) {
}

// Empty: the sync tag has no effect in TextRender.
void TextRender::onReadSyncTag(void) {
}

// Empty: the next page tag has no effect in TextRender.
void TextRender::onReadNextTag(u32 value) {
}

// TextRender::onReadSelectTag() (0x020a1340): records the position of the next select entry, in cells
void TextRender::onReadSelectTag(void) {
    selectTable[selectCount * 2] = startX / 8;
    selectTable[selectCount * 2 + 1] = posY / 8;
    selectCount = selectCount + 1;
}

// TextRender::onReadTextSETag() (0x020a1390): an empty tag handler (named after its vtable slot)
void TextRender::onReadTextSETag(Voice voice) {
}

// TextRender::onReadPictTag(Pictogram) (0x020a1394), plain name: draws the icon of the pictogram into the
// canvas at the current position (the icon sheet depends on the game state byte) and moves the position on by 16
void TextRender::onReadPictTag(Pictogram pictogram) {
    PictogramTable table = {{
        0, 0x92, 0x14, 0x12, 0x16, 0x17, 0x14, 0x1e, 0x13, 0, 0xc8, 0x49, 0x15, 0x11, 0x4d, 0x8a, 0xe, 0xf, 0x4b,
        0xc, 0x1f, 0x60, 0x1a, 0x59, 0x98, 0x5b, 0x5c, 0x10, 0x5b, 0x16, 0x17,
    }};
    u16 packed = table.entry[pictogram];
    u16 cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    BOOL alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    u8 *sheet;

    if (alt) {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x286);
    } else {
        sheet = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1be);
    }
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &canvas, startX, posY + offsetY);
    startX = startX + 0x10;
}

// TextRender::onReadButtonTag(Button) (0x020a1470), plain name: like the pictogram tag, with the button table; buttons
// 3 and 4 use fixed cells. After the icon the position is rounded to the cell grid and the palette of the two cell rows
// of the icon is set
void TextRender::onReadButtonTag(Button button) {
    ButtonTable table = {{0, 0xc0, 0xc1, 0xc0, 0xc0, 0xc2, 0xc3, 0, 0, 0xdd, 0xc4, 0xc7, 0xc5, 0xc6}};
    u16 packed = table.entry[button];
    u16 cell = ((packed & 0xc0) << 6) | 0x400 | (packed & 0x3f);
    BOOL alt = (gameState.themeNo == 1 || gameState.themeNo == 4);
    u8 *sheet;
    u16 *map;
    s32 row;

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
    IconToCanvas(sheet + (((u32)cell << 24) >> 17), &canvas, startX, posY + offsetY);
    if (startX > 0) {
        startX = (startX + 7) & 0xf8;
    }
    map = (u16 *)(screenBuffer + (((posY / 8) * 0x20 + startX / 8) << 1));
    for (row = 0; row < 2; row++) {
        map[row * 0x20] = (map[row * 0x20] & 0xfff) | (palette << 12);
        map[row * 0x20 + 1] = (map[row * 0x20 + 1] & 0xfff) | (palette << 12);
    }
    startX = startX + 0x10;
}

// TextRender::onReadBlankTag(int) (0x020a15e0): moves the start x by the (signed 16-bit) value
void TextRender::onReadBlankTag(int value) {
    startX = startX + (s16)value;
}

// TextRender::onReadCenterTag() (0x020a15f4): sets centered to 1
void TextRender::onReadCenterTag(void) {
    centered = 1;
}

// Empty: the right alignment tag has no effect in TextRender.
void TextRender::onReadRightTag(void) {
}

// Empty: the size tag has no effect in TextRender.
void TextRender::onReadSizeTag(int value) {
}

// Empty: the colour tag has no effect in TextRender.
void TextRender::onReadColorTag(ColorType color) {
}

// Empty: TextRender does not draw ruby text.
void TextRender::onReadRubyBeginTag(const Text *text) {
}

// Empty: TextRender does not draw ruby text.
void TextRender::onReadRubyEndTag(void) {
}

// TextRender::setCenteringParam(long, unsigned short const*) (0x020a1614): copies count centring values
void Knife_Message_TextRender_setCenteringParam(void *a, s32 count, const u16 *values) {
    TextRender *self = (TextRender *)a;
    s32 i;

    for (i = 0; i < count; i++) {
        self->centering[i] = values[i];
    }
}

// TextRender::setCentered (0x020a1644, name invented): sets centered
void Knife_Message_TextRender_setCentered(void *a, u8 value) {
    TextRender *self = (TextRender *)a;

    self->centered = value;
}

// TextRender::clearCanvas(int) (0x020a164c): clears the canvas with the low four bits of mode
void Knife_Message_TextRender_clearCanvas(void *a, s32 mode) {
    TextRender *self = (TextRender *)a;

    self->canvas.operations->clear(&self->canvas, mode & 0xf);
}

// KnifeInfoGetter (0x020a1668 to 0x020a16c4): the variables that the message tags ask the application
// for. The name of the empty function noop is invented; the debug build has none.

// KnifeInfoGetter::getVariable(int) const (0x020a1668): the variable index (0 to 3) of the message box, or 0 for other
// indexes; the fallback value while there is no message box
s32 KnifeInfoGetter::getVariable(int index) const {
    s32 value = 0;

    if (msg != NULL) {
        switch (index) {
        case 0:
            value = msg->params[0];
            break;
        case 1:
            value = msg->params[1];
            break;
        case 2:
            value = msg->params[2];
            break;
        case 3:
            value = msg->params[3];
            break;
        }
    } else {
        value = fallback;
    }
    return value;
}

// KnifeInfoGetter::noop() (0x020a16c0): does nothing
void KnifeInfoGetter::getPlayerName(int index, Text *text) const {
}

// TextLengthAnalyzer::TextLengthAnalyzer() (0x020a16c4): sets the vtable and clears the counts
void _ZN5Knife7Message18TextLengthAnalyzerC1Ev(TextLengthAnalyzer *self) {
    s32 i;

    *(void **)self = &_ZTVN5Knife7Message18TextLengthAnalyzerE[2];
    self->maxLength = 0;
    for (i = 0; i < 0x20; i++) {
        self->counts[i] = 0;
    }
    self->nonEmptyLines = 0;
    self->emptyLines = 0;
    self->lineIndex = 0;
    self->charCount = 0;
}

// TextLengthAnalyzer::onTerminate() (0x020a1704): the same count step as onReadNewLine, without the zero test
void TextLengthAnalyzer::onTerminate(void) {
    if (counts[lineIndex] > maxLength) {
        maxLength = counts[lineIndex];
    }
    if (counts != 0) {
        nonEmptyLines++;
    } else {
        emptyLines++;
    }
    lineIndex++;
}

// TextLengthAnalyzer::onReadPlainText(Text const*) (0x020a1748): adds the width of the first character of the text to
// the current line and counts the character
void TextLengthAnalyzer::onReadPlainText(const Text *text) {
    const Text *src = (const Text *)text;
    Text copy;
    u32 character;
    NNSG2dFont *font;
    s32 index;
    s8 width;

    copy = *src;
    character = copy.readFirstCharacter(0);
    font = KnifeApp_getFont(KnifeApp_getInstance());
    index = NNS_G2dFontFindGlyphIndex(font, (u16)character);
    if (index == 0xffff) {
        index = font->data->defaultGlyph;
    }
    width = NNS_G2dFontGetCharWidthsFromIndex(font, index)->advance;
    counts[lineIndex] += (u16)width;
    charCount++;
}

// TextLengthAnalyzer::onReadNewLine() (0x020a17e8): closes the current line and counts it as empty or not
void TextLengthAnalyzer::onReadNewLine(void) {
    if (counts[lineIndex] > maxLength) {
        maxLength = counts[lineIndex];
    }
    if (counts[lineIndex] != 0) {
        nonEmptyLines++;
    } else {
        emptyLines++;
    }
    lineIndex++;
}

// MessageSelect (0x020a1838 to 0x020a1a1c): the choice list of a message: init, setup and the per frame
// update.

// MessageSelect::init() (0x020a1838): clears the list
void Knife_Message_MessageSelect_init(void *a) {
    KnifeMessageSelect *self = (KnifeMessageSelect *)a;

    self->state = 0;
    self->count = 0;
    self->mode = 0;
    self->cursor = 0;
    self->selected = 0;
    self->result = 0;
    self->inputDelay = 0;
    self->visible = 1;
}

// MessageSelect::setup() (0x020a1864): sets up the list with count choices read from pairs of bytes (value, label)
void Knife_Message_MessageSelect_setup(void *a, u8 count, const u8 *items, s32 mode) {
    KnifeMessageSelect *self = (KnifeMessageSelect *)a;
    u32 i;

    self->state = 1;
    self->count = count;
    self->mode = mode;
    self->inputDelay = 10;
    self->cursor = 0;
    self->selected = 0;
    self->result = 0;
    for (i = 0; i < self->count; i++) {
        self->items[i].value = items[i * 2];
        self->items[i].label = items[i * 2 + 1];
    }
}

// MessageSelect update (0x020a18c4): reads the keys (the player's own in a wireless session), moves the state on and
// the selection with the up and down keys, and plays the cursor sound when the selection changes
void Knife_Message_MessageSelect_update(void *self) {
    KnifeMessageSelect *menu = (KnifeMessageSelect *)self;
    u16 keys;
    u8 oldSelected;
    void *app;

    app = KnifeApp_getInstance();
    keys = keysPressed;
    if (KnifeApp_isWirelessMode(app) != 0) {
        keys = playerKeys[localPlayerIndex];
    } else {
        Knife_Single_SinglePlay_GetInstance();
    }
    switch (menu->state) {
    case 0:
        return;
    case 1:
        menu->inputDelay--;
        if (menu->inputDelay == 0) {
            menu->state = 2;
        }
        break;
    case 2:
    case 3:
        break;
    }
    if (menu->count == 0) {
        menu->state = 3;
        return;
    }
    if (menu->state < 2) {
        return;
    }
    oldSelected = (u8)menu->selected;
    if (keys & 0x40) {
        menu->selected--;
    }
    if (keys & 0x80) {
        menu->selected++;
    } else if (keys & 1) {
        menu->state = 3;
        menu->result = 1;
        if (menu->visible != 0) {
            SoundReq(0x3e);
        }
    } else if ((keys & 8) || (keys & 2)) {
        menu->state = 3;
        menu->result = 2;
    }
    clamp_s8(menu->selected, 0, menu->count - 1);
    if (oldSelected != menu->selected && menu->visible != 0) {
        SoundReq(0x3d);
    }
}

// selectionDialog (0x020a1a1c to 0x020a237c): a message window with choices. Set up and doModal, the
// size and drawing of the frame, the message and choice display, and the open, move and close states.

extern u8 pauseDialogBuffer[];

// Knife_Message_selectionDialog_clear (0x020a1a1c, C++ symbol _Z35Knife_Message_selectionDialog_clearPv, declared in
// functions.h): clears 0x7c bytes at a
void Knife_Message_selectionDialog_clear(void *a) {
    MI_CpuFill8(a, 0, 0x7c);
}

// selectionDialog::initWithMsgScrn(KNIFE_MSGSCRN const*) (0x020a1a30): resets the state and copies the message screen
void Knife_Message_selectionDialog_initWithMsgScrn(void *a, const void *msgScrn) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->msgId = 0;
    self->state = 2;
    self->widthCells = 1;
    self->heightCells = 1;
    self->timer = 0;
    self->speed = 0x200;
    self->fillColor = 0;
    self->initialSelection = 0;
    self->highlightPalette = 0;
    Knife_Message_MessageSelect_init(self);
    MIi_CpuCopy32(msgScrn, self->msgScrn, 0x38);
}

// selectionDialog::doModal(unsigned short, long, unsigned char, unsigned char) (0x020a1a88): opens the dialog for the
// message index: sets the animation state, loads the frame graphics for the dialog kind into the character buffer (the
// right part for a pointer dialog, the left part otherwise), measures the text to get the size and starts the choices
extern "C" void Knife_Message_selectionDialog_doModal(void *dialog, u16 msgId, s32 a, u8 b, u8 c) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)dialog;
    TextRenderMsgScrn *scrn = (TextRenderMsgScrn *)self->msgScrn;
    SelDialogCharTable table = {{
        0x00000000, 0x11111111, 0x22222222, 0x33333333, 0x44444444, 0x55555555, 0x66666666, 0x77777777,
        0x88888888, 0x99999999, 0xaaaaaaaa, 0xbbbbbbbb, 0xcccccccc, 0xdddddddd, 0xeeeeeeee, 0xffffffff,
    }};
    s32 frameSize;
    u8 *frame;
    u32 width;
    s32 w;
    s32 rows;
    s32 height;
    s32 cols;

    self->initialSelection = b;
    self->state = 2;
    self->unk_69 = c;
    self->msgId = msgId;
    self->timer = 0;
    *(s16 *)((u8 *)self + 0x6c) = 0x10;
    self->speed = 0x200;
    self->offsetY = a;
    if (*((u8 *)scrn + 0x12) & 1) {
        frame = (u8 *)KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &frameSize, 0x200 - 0x4a);
        self->fillColor = table.v[*((u8 *)scrn + 0x17)];
        if (self->unk_69 != 0) {
            MIi_CpuCopyFast(frame + ((u32)((*((u8 *)scrn + 0x12) & 0xe) * frameSize) >> 1), scrn->charBase, 0xe0);
            MI_CpuFill8(scrn->charBase + 0xe0, (u8)self->fillColor, 0x20);
            scrn->charBase = scrn->charBase + 0x100;
        } else {
            MIi_CpuCopyFast(frame + 0x300, scrn->charBase + 0x1100, 0x100);
            MI_CpuFill8(scrn->charBase + 0x2e0 + 0x1000, (u8)self->fillColor, 0x20);
            scrn->charBase = scrn->charBase + 0x1300;
        }
        w = knife_GetFontStrWidth_04c2e0(msgId, 1, scrn->appWork);
        cols = *((u8 *)scrn + 0x14);
        {s32 lines = (w >> 16) & 0xff;
        rows = (w >> 24) * *((u8 *)scrn + 0x16);
        if (cols == 0) {
            cols = (u16)w;
        }
        height = rows + (lines << 1);}

        if (scrn->widthPx < cols) {
            cols = scrn->widthPx;
        }
        self->widthCells = (cols + 7) / 8;
        scrn->heightCells = height;
        self->heightCells = height;
    }
    Knife_Message_MessageSelect_init(self);
    self->visible = (self->visibleRequest != 0) ? 1 : 0;
    if (self->visibleRequest != 0) {
        SoundReq(0x43);
    }
    messageRequest.phase = 3;
}

// selectionDialog::getFrameSize(long*, long*, long*, long*) (0x020a1c60): the size of the frame at the current
// animation time, and its position. Flag 0x10 centres the frame on the middle of the screen; flag 1 gives x.
void Knife_Message_selectionDialog_getFrameSize(void *a, s32 *x, s32 *y, s32 *z, s32 *w) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    s16 cols = ScaleSize(self->widthCells, self->timer);
    s16 rows = ScaleSize(self->heightCells, self->timer);

    if (cols < 3) {
        cols = 2;
    }
    if (rows < 3) {
        rows = 2;
    }
    if (self->msgScrn[0x13] & 0x10) {
        *y = 12 - HalfCells(rows);
    } else {
        *y = self->offsetY + (self->heightCells - rows) / 2;
    }
    if (self->msgScrn[0x13] & 0x01) {
        *x = 16 - HalfCells((cols + 1) & 0xfe);
    }
    *w = rows + 2;
    *z = rows + 2;
}

// selectionDialog::isModal() const (0x020a1d08): true unless the dialog is idle or finished
BOOL Knife_Message_selectionDialog_isModal(const void *a) {
    const KnifeSelectDialog *self = (const KnifeSelectDialog *)a;

    if (self->state == 0 || self->state == 6) {
        return 0;
    }
    return 1;
}

// selectionDialog::getResult() const (0x020a1d20): the choice once the dialog is finished, else 0
extern "C" u8 Knife_Message_selectionDialog_getResult(const void *a);
u8 Knife_Message_selectionDialog_getResult(const void *a) {
    const KnifeSelectDialog *self = (const KnifeSelectDialog *)a;

    if (self->state != 6) {
        return 0;
    }
    return self->result;
}

// selectionDialog::update_open() (0x020a1d34): opens the dialog by 0x200 per frame, returns true when it is fully open
BOOL Knife_Message_selectionDialog_update_open(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->timer += self->speed;
    if (self->timer >= 0x1000) {
        self->timer = 0x1000;
    }
    Knife_Message_selectionDialog_dispFrame(self);
    return self->timer == 0x1000;
}

// selectionDialog::dispFrame() (0x020a1d78): draws the frame at the size given by the animation scale, the top row
// through MessageFrameDisp and the rows below it filled with the base tile plus 7
void Knife_Message_selectionDialog_dispFrame(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    s16 cols = ScaleSize(self->widthCells, self->timer);
    s16 rows = ScaleSize(self->heightCells, self->timer);
    u16 *tiles;

    if (cols < 3) {
        cols = 2;
    }
    if (rows < 3) {
        rows = 2;
    }
    tiles = *(u16 **)self->msgScrn;
    if (self->msgScrn[0x13] & 0x10) {
        tiles += (12 - HalfCells(rows)) * 32;
    } else {
        tiles += ((self->heightCells - rows) / 2) * 32;
    }
    if (self->msgScrn[0x13] & 0x01) {
        cols = (s16)((cols + 1) & 0xfe);
        tiles += 16 - HalfCells(cols);
    }
    u16 attr;
    if (self->unk_69 != 0) {
        attr = *(u16 *)&self->msgScrn[0x10] & 0x3ff;
    } else {
        attr = (*(u16 *)&self->msgScrn[0x10] & 0x3ff) - 8;
    }
    MessageFrameDisp(tiles, cols, rows, attr | ((self->msgScrn[0x12] & 0xf0) << 8));
    u16 fill = *(u16 *)&self->msgScrn[0x10] + 7;
    tiles++;
    while (rows-- > 0) {
        u16 *ptr;
        s32 n;

        tiles += 32;
        ptr = tiles;
        n = cols;
        while (n-- > 0) {
            *ptr++ = fill;
        }
    }
}

// selectionDialog::clearFrame() (0x020a1ebc): clears the frame that dispFrame draws at the current animation time, the
// border through MessageFrameClear and the inside here. msgScrn starts with the screen buffer; byte 0x13 of it (object
// +0x3b) holds the frame flags.
void Knife_Message_selectionDialog_clearFrame(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    s16 cols = ScaleSize(self->widthCells, self->timer);
    s16 rows = ScaleSize(self->heightCells, self->timer);
    u16 *tiles;

    if (cols < 3) {
        cols = 2;
    }
    if (rows < 3) {
        rows = 2;
    }
    tiles = *(u16 **)self->msgScrn;
    if (self->msgScrn[0x13] & 0x10) {
        tiles += (12 - HalfCells(rows)) * 32;
    } else {
        tiles += ((self->heightCells - rows) / 2) * 32;
    }
    if (self->msgScrn[0x13] & 0x01) {
        cols = (s16)((cols + 1) & 0xfe);
        tiles += 16 - HalfCells(cols);
    }
    MessageFrameClear(tiles, cols, rows, 0);
    tiles++;
    while (rows-- > 0) {
        u16 *ptr;
        s32 n;

        tiles += 32;
        ptr = tiles;
        n = cols;
        while (n-- > 0) {
            *ptr++ = 0;
        }
    }
}

// selectionDialog::dispMessage() (0x020a1fbc): shows the message of the dialog. The message screen info of the dialog
// is copied, moved to the middle of the screen (by the size of the choices) and given to the text render of the
// application, which draws the text; then the choice list is set up from the result
void Knife_Message_selectionDialog_dispMessage(void *dialog) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)dialog;
    TextRenderMsgScrn info;
    KnifeApp *app;

    MI_CpuCopy8(self->msgScrn, &info, 0x38);
    if (info.unk_12[1] & 0x10) {
        info.screenBuffer += (0xc - (self->heightCells / 2 + 1)) << 6;
    }
    info.screenBuffer += 0x40;
    info.charInfo += 8;
    if (info.unk_12[1] & 1) {
        knife_GetFontStrWidth_04c2e0(self->msgId, 0, info.appWork);
        info.screenBuffer += (0x10 - self->widthCells / 2) << 1;
        info.widthPx = self->widthCells << 3;
    }
    app = KnifeApp_getInstance();
    Knife_Message_TextRender_setOffsetY(&app->textRender, 2);
    Knife_Message_TextRender_setLineHeight(&app->textRender, 0x10);
    Knife_Message_TextRender_setupCanvas(&app->textRender, &info, self->msgId);
    Knife_Message_TextRender_clearCanvas(&app->textRender, self->fillColor);
    KnifeApp_MessageRequest(KnifeApp_getInstance(), self->msgId, info.appWork, &app->textRender, 0);
    *(u32 *)&self->entryTiles = (u32)app->textRender.screenBuffer;
    Knife_Message_MessageSelect_setup(self, app->textRender.selectCount, app->textRender.selectTable, 1);
    self->selected = self->initialSelection;
}

// selectionDialog::stop() (0x020a20e0): clears the frame and the state when the dialog is shown
void Knife_Message_selectionDialog_stop(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    if (self->state == 0) {
        return;
    }
    Knife_Message_selectionDialog_clearFrame(self);
    self->state = 0;
    self->timer = 0;
}

// selectionDialog::close() (0x020a2108): moves the dialog to the closing state (5), and plays the close sound when the
// dialog was modal and is visible
void Knife_Message_selectionDialog_close(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    if (Knife_Message_selectionDialog_isModal(self)) {
        self->state = 5;
        if (self->visibleRequest != 0) {
            SoundReq(0x44);
        }
    }
}

// selectionDialog::setVisible(bool) (0x020a2138): stores the request and the visible flag
void Knife_Message_selectionDialog_setVisible(void *a, s32 visible) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    self->visibleRequest = visible;
    self->visible = self->visibleRequest != 0;
}

#pragma opt_common_subs off
// selectionDialog::update_move() (0x020a2154): writes the entries of the dialog to the tile buffer. The selected entry
// gets the two-row highlight (base tile + 5 and + 6), the others the tile found at the first unselected entry. Returns
// 1 once the choice is made (state 3).
BOOL Knife_Message_selectionDialog_update_move(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    u16 *tiles;
    u32 i;
    u16 otherTile;
    u16 highlight;

    KnifeApp_getInstance();
    tiles = self->entryTiles;
    for (i = 0; i < self->count; i++) {
        if (i != self->selected) {
            otherTile = tiles[self->entries[i].cellX + (self->entries[i].cellY << 5)];
            break;
        }
    }
    Knife_Message_MessageSelect_update(self);
    if (self->selectState != 3) {
        s32 attr;
        s32 pal = self->highlightPalette;
        if (self->unk_69 != 0) {
            attr = *(u16 *)&self->msgScrn[0x10] & 0x3ff;
        } else {
            attr = (*(u16 *)&self->msgScrn[0x10] & 0x3ff) - 8;
        }
        highlight = attr | (pal << 12);
        highlight += 5;
        for (i = 0; i < self->count; i++) {
            s32 index = self->entries[i].cellX + (self->entries[i].cellY << 5);
            if (i == self->selected) {
                tiles[index] = highlight;
                tiles[index + 0x20] = highlight + 1;
            } else {
                tiles[index] = otherTile;
                tiles[index + 0x20] = otherTile;
            }
        }
        return 0;
    }
    return 1;
}
#pragma opt_common_subs reset

// selectionDialog::update_close() (0x020a2268): clears the frame buffer, closes the dialog step by step, returns true
// once it is fully closed
BOOL Knife_Message_selectionDialog_update_close(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;

    MI_CpuFill(pauseDialogBuffer, 0, 0x800);
    self->timer = self->timer - self->speed;
    if (self->timer <= 0) {
        Knife_Message_selectionDialog_clearFrame(self);
        self->timer = 0;
    } else {
        Knife_Message_selectionDialog_dispFrame(self);
    }
    return self->timer == 0;
}

// selectionDialog::update() (0x020a22cc): runs the state machine of the dialog, returns true once it has finished
BOOL Knife_Message_selectionDialog_update(void *a) {
    KnifeSelectDialog *self = (KnifeSelectDialog *)a;
    BOOL finished = 0;

    switch (self->state) {
    case 2:
        if (Knife_Message_selectionDialog_update_open(self)) {
            self->state = 3;
        }
        break;
    case 3:
        Knife_Message_selectionDialog_dispMessage(self);
        self->state = 4;
        break;
    case 4:
        if (Knife_Message_selectionDialog_update_move(self)) {
            self->state = 5;
            if (self->visibleRequest != 0) {
                SoundReq(0x44);
            }
        }
        break;
    case 5:
        if (Knife_Message_selectionDialog_update_close(self)) {
            self->state = 6;
        }
        break;
    case 6:
        self->state = 0;
        messageRequest.phase = 0;
        finished = 1;
        break;
    default:
        break;
    }
    return finished;
}
