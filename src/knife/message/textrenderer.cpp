#include "engine/functions.h"
#include "global.h"
#include "knife/message/textrender.h"
#include "knife/app/knife_app.h"
#include "knife/message/message_classes.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/text_box_api.h"
#include "knife/message/pictogram.h"
#include "engine/tilemap_fill.h"
#include "sdk/os/os_terminate.h"
#include "sdk/gx/g2.h"
#include "knife/comm/multisio.h"
#include "engine/com_work.h"
#include "knife/comm/wireless_manager.h"
#include "knife/message/texttags.h"
#include "knife/message/wstr.h"

// TextRenderer: lays the tokens of a message out on a render target. Initialize and finalize, renderText and the token
// analysis, line and width measuring, BG and OBJ output, screen and name lookups, the tag handlers.

using namespace Knife::Message;

static const u16 textRenderer_emptyText[] = {0};

// Kind of each background by BG mode: 0 text, 1 affine, 2 extended affine, 3 large bitmap, -1 none
static const s32 textRenderer_bgKindTable[8][4] = {
    {0, 0, 0, 0},
    {0, 0, 0, 1},
    {0, 0, 1, 1},
    {0, 0, 0, 2},
    {0, 0, 1, 2},
    {0, 0, 2, 2},
    {-1, -1, 3, -1},
    {-1, -1, -1, -1},
};

TextRenderer::TextRenderer() {
    pool = NULL;
    initialized = 0;
}

TextRenderer::~TextRenderer() {
    finalize();
}

// TextRenderer::initialize(unsigned long) (0x020a4ff0): allocates the pool (a multiple of 0x20 bytes) and sets up the
// tokenizer
BOOL TextRenderer::initialize(u32 size) {
    KnifeApp *app;

    finalize();
    size &= ~0x1fu;
    if (size < 0x20) {
        return FALSE;
    }
    pool = EL_GetGlobalAdr(size, 0x20);
    if (pool == NULL) {
        finalize();
        return FALSE;
    }
    poolSize = size;
    app = KnifeApp_getInstance();
    if (Knife_Message_TextTokenizer_initialize(&tokenizer, ((KnifeApp *)app)->messageData, ((KnifeApp *)app)->messageDataSize, pool, poolSize) != 0) {
        initialized = 1;
        return TRUE;
    }
    finalize();
    return FALSE;
}

// TextRenderer::finalize() (0x020a507c): frees the pool, clears the buffers and the context
void TextRenderer::finalize(void) {
    Knife_Message_TextTokenizer_finalize(&tokenizer);
    if (pool != NULL) {
        GlobalFree(pool);
        pool = NULL;
    }
    poolSize = 0;
    MI_CpuFill8(sceneArgs, 0, 0x10);
    MI_CpuFill8(screenBuffer, 0, 0x20);
    target = 0;
    pictogramRenderers[0] = 0;
    pictogramRenderers[1] = 0;
    charSpacing = 0;
    lineSpacing = 0;
    tokenList = NULL;
    tokenListCount = 0;
    countingLines = 0;
    measuringWidth = 0;
    lineCount = 0;
    lineWidth = 0;
    maxLineWidth = 0;
    resetContext();
    initialized = 0;
}

// Pictogram renderer of the main screen (0x020a510c)
void TextRenderer::setMainPictogramRenderer(PictogramRenderer *renderer) {
    pictogramRenderers[0] = renderer;
}

// Pictogram renderer of the sub screen (0x020a5114)
void TextRenderer::setSubPictogramRenderer(PictogramRenderer *renderer) {
    pictogramRenderers[1] = renderer;
}

// Stores the screen buffer of BG index on the main screen (flag true) or on the sub screen (flag false).
void TextRenderer::setScreenBuffer(void *buffer, bool isObj, s32 index) {
    screenBuffer[index + (isObj ? 0 : 4)] = buffer;
}

// TextRenderer::renderText(RenderTarget const*, unsigned long, Language) (0x020a5138): tokenizes the message id and
// analyzes the tokens
s32 TextRenderer::renderText(const RenderTarget *target, u32 textId, Language language) {
    s32 result = 0;

    tokenList = NULL;
    tokenListCount = 0;
    if (tokenizer.tokenize(textId, language, this)) {
        result = analyzeAllTokens(target);
    }
    return result;
}

// TextRenderer::renderText(RenderTarget const*, unsigned short const*) (0x020a5184): tokenizes a string and analyzes it
s32 TextRenderer::renderText(const RenderTarget *target, const u16 *str) {
    s32 result = 0;

    tokenList = NULL;
    tokenListCount = 0;
    if (tokenizer.tokenize(str)) {
        result = analyzeAllTokens(target);
    }
    return result;
}

// TextRenderer::renderText(RenderTarget const*, Text const*) (0x020a51c8): tokenizes a Text and analyzes it
s32 TextRenderer::renderText(const RenderTarget *target, const Text *text) {
    s32 result = 0;

    tokenList = NULL;
    tokenListCount = 0;
    if (tokenizer.tokenize(text)) {
        result = analyzeAllTokens(target);
    }
    return result;
}

// TextRenderer::renderTokens (0x020a520c, name invented): stores an explicit token list and count, then analyzes (tail
// call)
s32 TextRenderer::renderTokens(const RenderTarget *target, void **list, s32 count) {
    tokenList = list;
    tokenListCount = count;
    return analyzeAllTokens(target);
}

// TextRenderer::analyzeAllTokens(RenderTarget const*) (0x020a5220): resets the layout, analyzes every token and draws
// the text as the target mode asks
s32 TextRenderer::analyzeAllTokens(const RenderTarget *newTarget) {
    s32 lastLine = -1;
    s32 count;
    s32 i;

    target = newTarget;
    clearCanvas(0);
    countTotalLines();
    count = getNumberOfTokens();
    resetContext();
    maxLineWidth = 0;
    posX = newTarget->textStartX;
    posY = newTarget->textStartY;
    if (count > 0) {
        for (i = 0; i < count; i++) {
            if (lastLine != currentLine) {
                lastLine = currentLine;
                calcCurrentLineWidth(i);
            }
            Token *token = getToken(i);
            token->analyze(this, 0);
        }
    }
    target = NULL;
    switch (newTarget->mode) {
    case 4:
    case 14:
        return renderOBJText(newTarget);
    case 5:
    case 15:
        return renderNothing(newTarget);
    default:
        return renderBGText(newTarget);
    }
}

// TextRenderer::getNumberOfTokens() const (0x020a5340): the count of the token list, or of the tokenizer
s32 TextRenderer::getNumberOfTokens(void) const {
    if (tokenList != NULL) {
        return tokenListCount;
    }
    return tokenizer.tokenCount;
}

// TextRenderer::getToken(int) const (0x020a5354): the token at index of the token list, or of the tokenizer
Token *TextRenderer::getToken(s32 index) const {
    if (tokenList != NULL) {
        return (Token *)tokenList[index];
    }
    return tokenizer.tokens[index];
}

// TextRenderer::resetContext() (0x020a536c): clears the counters of the current context
void TextRenderer::resetContext(void) {
    currentLine = 0;
    posY = 0;
    posX = 0;
    colorIndex = 0;
}

// TextRenderer::countTotalLines() (0x020a5384): measures every token with the analyzer (measuring mode), counting the
// line breaks into lineCount
s32 TextRenderer::countTotalLines(void) {
    s32 tokenCount = getNumberOfTokens();
    s32 i;

    resetContext();
    lineCount = 0;
    lineWidth = 0;
    maxLineWidth = 0;
    countingLines = 1;
    measuringWidth = 0;
    for (i = 0; i < tokenCount; i++) {
        Token *token = getToken(i);
        token->analyze(this, 0);
    }
    lineCount = lineCount + 1;
    countingLines = 0;
    return 0;
}

// TextRenderer::calcCurrentLineWidth(int) (0x020a5410): measures the tokens from lineStart until a line break and keeps
// the widest line width in maxLineWidth
s32 TextRenderer::calcCurrentLineWidth(s32 lineStart) {
    s32 tokenCount = getNumberOfTokens();
    s32 i;

    lineWidth = posX;
    countingLines = 0;
    measuringWidth = 1;
    for (i = lineStart; i < tokenCount; i++) {
        Token *token = getToken(i);
        token->analyze(this, 0);
        if (measuringWidth == 0) {
            break;
        }
    }
    lineWidth = lineWidth - charSpacing;
    if (lineWidth < 0) {
        lineWidth = 0;
    }
    if (maxLineWidth < lineWidth) {
        maxLineWidth = lineWidth;
    }
    measuringWidth = 0;
    return 0;
}

// TextRenderer::calcTextWidth(Text const*) const (0x020a54bc): the width of the text in pixels, the advance of every
// character plus the spacing of the renderer (charSpacing)
s32 TextRenderer::calcTextWidth(const Text *text) const {
    NNSG2dFont *font;
    Text copy;
    u32 ch;
    s32 width;
    u32 index;
    NNSG2dGlyphWidth *glyph;

    font = KnifeApp_getFont(KnifeApp_getInstance());
    copy = *text;
    width = 0;
    ch = copy.readFirstCharacterAndStep(0);
    while (ch != 0) {
        index = NNS_G2dFontFindGlyphIndex(font, (u16)ch);
        if (index == 0xffff) {
            index = font->data->defaultGlyph;
        }
        glyph = NNS_G2dFontGetCharWidthsFromIndex(font, index);
        s32 step = width + glyph->advance;
        width = step + charSpacing;
        ch = copy.readFirstCharacterAndStep(0);
    }
    return width;
}

// Draws pictogram id at the current position, plus the pictogram offset of the target, with the pictogram renderer
// chosen by the target mode. Returns the OAM index, or -1.
s32 TextRenderer::renderPictogram(PictogramID id) {
    const RenderTarget *target = this->target;
    PictogramRenderer *renderer = pictogramRenderers[target->mode / 5];
    if (!renderer) return -1;
    return renderer->renderPictogram(id, target->pictogramOffsetX + posX,
                                    target->pictogramOffsetY + posY, target->pictogramPriority);
}

// Shows the text canvas of the target on its background: fills the screen with consecutive tile numbers in the format
// of the BG kind (text, affine or extended affine). Returns 1.
s32 TextRenderer::renderBGText(const RenderTarget *target) {
    s32 isMain;
    s32 kind;
    void *buffer;
    s32 x;
    s32 width;
    void *screen;
    s32 y;
    s32 bgMode;
    s32 index;
    isMain = target->mode < 10;
    index = target->mode % 10;
    x = target->cellX;
    y = target->cellY;
    bgMode = getBgMode(isMain);
    kind = getBgKind(index, bgMode);
    width = getScreenWidth(isMain, index);
    buffer = getScreenBuffer(isMain, index);
    screen = getScreenAddress(isMain, index, bgMode, x, y);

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

// Shows the text canvas of an OBJ target: arranges OBJ over it for the OBJ mapping mode of the screen, then sets the
// priority and palette of each. Returns 1.
s32 TextRenderer::renderOBJText(const RenderTarget *target) {
    const RenderTarget *t = target;
    s32 mode = t->mode;
    s32 bits;
    s32 flag;
    s32 sel;
    s32 count;
    s32 i;
    GXOamAttr *cell = (GXOamAttr *)t->oamBase;

    bits = (mode < 10) ? (*(volatile u32 *)0x04000000 & 0x300010) : (*(volatile u32 *)0x04001000 & 0x300010);
    flag = 0;
    if (t->color256) flag = 1;
    if (bits == 0) {
        count = NNS_G2dArrangeOBJ2DRect((u8 *)&cell[t->firstOamIndex], t->widthCells, t->heightCells, t->cellX, t->cellY, flag, t->charOffset);
    } else {
        switch (bits) {
        case 0x10:
            sel = 0;
            break;
        case 0x100010:
            sel = 1;
            break;
        case 0x200010:
            sel = 2;
            break;
        case 0x300010:
            sel = 3;
            break;
        default:
            sel = 0;
            break;
        }
        count = NNS_G2dArrangeOBJ1D(&cell[t->firstOamIndex], t->widthCells, t->heightCells, t->cellX, t->cellY, flag, t->charOffset, sel);
    }
    for (i = 0; i < count; i++) {
        GXOamAttr *entry = &cell[t->firstOamIndex + i];
        u32 attr = *(u32 *)&entry->attr2;
        attr = (attr & ~0xf000) | ((t->extra & 0xf) << 12);
        attr = (attr & ~0xc00) | ((t->objPriority & 3) << 10);
        *(u32 *)&entry->attr2 = attr;
    }
    return 1;
}

// TextRenderer::returnZero() (0x020a58ac): a default that returns 0
s32 TextRenderer::renderNothing(const RenderTarget *target) {
    return 0;
}

// TextRenderer::clearCanvas(unsigned char) (0x020a58b4): fills the canvas of the target with the color value
void TextRenderer::clearCanvas(u8 value) {
    NNSG2dCharCanvas *canvas = (NNSG2dCharCanvas *)&target->canvas;

    canvas->operations->clear(canvas, value);
}

// TextRenderer::getBgMode(bool) (0x020a58d0): the BG mode (bits 0 to 2) of DISPCNT of the main screen (nonzero flag)
// or the sub screen (zero flag). The two register reads go through volatile locals.
s32 TextRenderer::getBgMode(s32 isMain) {
    volatile u32 mainCnt;
    volatile u32 subCnt;
    if (isMain) {
        mainCnt = *(volatile u32 *)0x04000000;
        return (s32)((mainCnt << 29) >> 29);
    }
    subCnt = *(volatile u32 *)0x04001000;
    return (s32)((subCnt << 29) >> 29);
}

// TextRenderer::getScreenAddress(bool, int, int, int, int) const (0x020a590c): the address of the cell (x, y) of the
// screen buffer of the layer, a 16-bit cell for the table values 0 and 2 and a byte for 1; NULL for other values
void *TextRenderer::getScreenAddress(s32 isMain, s32 index, s32 bgMode, s32 x, s32 y) const {
    s32 table;
    u8 *screen;
    s32 width;

    table = getBgKind(index, bgMode);
    screen = (u8 *)getScreenBuffer(isMain, index);
    width = getScreenWidth(isMain, index);
    switch (table) {
    case 0:
        return screen + (width * y + x) * 2;
    case 1:
        return screen + (width * y + x);
    case 2:
        return screen + (width * y + x) * 2;
    }
    return NULL;
}

// Returns the screen buffer stored for BG index (main screen when isMain is nonzero, sub screen otherwise), or the
// screen base of that hardware BG when none is stored.
void *TextRenderer::getScreenBuffer(s32 isMain, s32 index) const {
    s32 layer = (isMain ? 0 : 4) + index;
    void *buffer = screenBuffer[layer];

    if (buffer != NULL) {
        return buffer;
    }
    switch (layer) {
    case 0:
        return G2_GetBG0ScrPtr();
    case 1:
        return G2_GetBG1ScrPtr();
    case 2:
        return G2_GetBG2ScrPtr();
    case 3:
        return G2_GetBG3ScrPtr();
    case 4:
        return G2S_GetBG0ScrPtr();
    case 5:
        return G2S_GetBG1ScrPtr();
    case 6:
        return G2S_GetBG2ScrPtr();
    case 7:
        return G2S_GetBG3ScrPtr();
    }
    return NULL;
}

// TextRenderer::getTableValue(int, int) (0x020a5a44): word number index of row
u32 TextRenderer::getBgKind(s32 index, s32 bgMode) {
    return textRenderer_bgKindTable[bgMode][index];
}

#define BG_CNT(addr) (*(volatile u16 *)(addr))

#define SCREEN_WIDTH_AFFINE(addr)              switch (BG_CNT(addr) & 0xc000) {           case 0:                                        return 0x80;                           case 0x4000:                                   return 0x100;                          case 0x8000:                                   return 0x200;                          case 0xc000:                                   return 0x400;                          }                                          break

// Returns the width in pixels of the screen of BG index (main screen when isMain is nonzero, sub otherwise), from its
// control register; for BG 2 and 3 it depends on the BG mode. Unknown layers terminate.
s32 TextRenderer::getScreenWidth(s32 isMain, s32 index) {
    s32 bgMode = getBgMode(isMain);
    s32 layer = 0;

    if (isMain == 0) {
        layer = 10;
    }
    switch (index + layer) {
    case 0:
        return (BG_CNT(0x4000008) & 0x4000) ? 0x200 : 0x100;
    case 1:
        return (BG_CNT(0x400000a) & 0x4000) ? 0x200 : 0x100;
    case 2:
        if (bgMode == 0) {
            return (BG_CNT(0x400000c) & 0x4000) ? 0x200 : 0x100;
        }
        SCREEN_WIDTH_AFFINE(0x400000c);
    case 3:
        if (bgMode == 0) {
            return (BG_CNT(0x400000e) & 0x4000) ? 0x200 : 0x100;
        }
        SCREEN_WIDTH_AFFINE(0x400000e);
    case 10:
        return (BG_CNT(0x4001008) & 0x4000) ? 0x200 : 0x100;
    case 11:
        return (BG_CNT(0x400100a) & 0x4000) ? 0x200 : 0x100;
    case 12:
        if (bgMode == 0) {
            return (BG_CNT(0x400100c) & 0x4000) ? 0x200 : 0x100;
        }
        SCREEN_WIDTH_AFFINE(0x400100c);
    case 13:
        if (bgMode == 0) {
            return (BG_CNT(0x400100e) & 0x4000) ? 0x200 : 0x100;
        }
        SCREEN_WIDTH_AFFINE(0x400100e);
    }
    OS_Terminate();
    return 0;
}

// TextRenderer::getSceneArg(int) (0x020a5d38, name invented): argument index of the text on screen
s32 TextRenderer::getVariable(int index) const {
    return sceneArgs[index];
}

// TextRenderer::getPlayerName(int, Text *) const (0x020a5d44), plain name: sets out to the
// name of player index (the local save name outside a wireless session, the group member name inside one), or to an
// empty string
void TextRenderer::getPlayerName(int index, Text *out) const {
    s32 count;
    const u16 *name;
    void *manager;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        manager = Knife_Comm_WirelessManager_getInstance();
        s32 state = ((Knife::Comm::WirelessManager *)(manager))->getState();
        count = 0;
        if (state == 8 || state == 0xb) {
            count = Knife_Comm_WirelessManager_getLinkLevel(manager);
        }
        if (index < count) {
            ComPacket *member = &comWork.recv[index];
            name = member->name;
            out->ces = (ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
            out->data = name;
            out->size = Wstr_Length(name) << 1;
            return;
        }
    } else if (index == 0) {
        name = saveSlots[multiSioSelect.index].str08;
        out->ces = (ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
        out->data = name;
        out->size = Wstr_Length(name) << 1;
        return;
    }
    out->ces = (ICharacterEncodingScheme *)Knife_Message_getCESObject_021770b4();
    out->data = textRenderer_emptyText;
    out->size = 0;
}

// TextRenderer::onReadPlainText(Text const*) (0x020a5e28): when the text is only measured (measuringWidth) the width is
// added to lineWidth, otherwise every character is drawn at posX and the position advances by its width plus the
// spacing
void TextRenderer::onReadPlainText(const Text *text) {
    Text copy;
    NNSG2dFont *font;
    u32 ch;

    if (countingLines != 0) {
        return;
    }
    if (measuringWidth != 0) {
        lineWidth += calcTextWidth(text);
        return;
    }
    font = KnifeApp_getFont(KnifeApp_getInstance());
    copy = *text;
    ch = copy.readFirstCharacterAndStep(0);
    if (ch == 0) {
        return;
    }
    do {
        const u8 *slot = (const u8 *)target + colorIndex;
        s32 width = NNS_G2dCharCanvasDrawChar((void *)&target->canvas, font, posX, posY, slot[0x60], (u16)ch);
        posX += width + charSpacing;
        ch = copy.readFirstCharacterAndStep(0);
    } while (ch != 0);
}

// TextRenderer::onReadNewLine() (0x020a5f14): counts a line break while measuring; otherwise it ends the line, takes
// the target's line position and adds the line cell height of the font
void TextRenderer::onReadNewLine(void) {
    if (countingLines != 0) {
        lineCount++;
        return;
    }
    if (measuringWidth != 0) {
        measuringWidth = 0;
        return;
    }
    {
        NNSG2dFont *font = KnifeApp_getFont(KnifeApp_getInstance());

        posX = target->textStartX;
        posY = posY + (lineSpacing + font->data->bitmap->cellHeight);
        currentLine = currentLine + 1;
    }
}

// Ignores the wait tag, like the other handlers written this way: the load and compare of countingLines are what is
// left of a debug-only action that is compiled out. C++ drops such dead code at -O4, so they are written as
// instructions.
asm void TextRenderer::onReadWaitTag(int value) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Ignores the auto advance tag (see onReadWaitTag).
asm void TextRenderer::onReadAutoTag(int value) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Ignores the sync tag (see onReadWaitTag).
asm void TextRenderer::onReadSyncTag(void) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Ignores the next page tag (see onReadWaitTag).
asm void TextRenderer::onReadNextTag(u32 value) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Ignores the select tag (see onReadWaitTag).
asm void TextRenderer::onReadSelectTag(void) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Ignores the sound tag (see onReadWaitTag).
asm void TextRenderer::onReadTextSETag(Voice voice) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// TextRenderer::onReadPictTag(Pictogram) (0x020a5fd4): a picture while the text is measured adds its width, otherwise
// it is drawn and its width is added to the line
void TextRenderer::onReadPictTag(Pictogram pictogram) {
    if (countingLines != 0) {
        return;
    }
    if (measuringWidth != 0) {
        s32 advance = charSpacing + 0x10;
        lineWidth = lineWidth + advance;
        return;
    }
    renderPictogram((PictogramID)(pictogram - 1));
    {
        s32 advance = charSpacing + 0x10;
        posX = posX + advance;
    }
}

// TextRenderer::onReadButtonTag(Button) (0x020a602c): as onReadPictTag, with the button's picture index
void TextRenderer::onReadButtonTag(Button button) {
    if (countingLines != 0) {
        return;
    }
    if (measuringWidth != 0) {
        s32 advance = charSpacing + 0x10;
        lineWidth = lineWidth + advance;
        return;
    }
    renderPictogram((PictogramID)(button + 0x1b));
    {
        s32 advance = charSpacing + 0x10;
        posX = posX + advance;
    }
}

// TextRenderer::onReadBlankTag(int) (0x020a6084): adds a blank of the given width to the measured or line position
void TextRenderer::onReadBlankTag(int width) {
    if (countingLines != 0) {
        return;
    }
    if (measuringWidth != 0) {
        lineWidth = lineWidth + width;
    } else {
        posX = posX + width;
    }
}

// TextRenderer::onReadCenterTag() (0x020a60b4): centres the current line: half of the target width minus the line width
void TextRenderer::onReadCenterTag(void) {
    if (countingLines != 0 || measuringWidth != 0) {
        return;
    }
    posX = (target->widthCells * 8 - lineWidth) / 2;
}

// TextRenderer::onReadRightTag() (0x020a60e8): aligns the current line to the right edge of the target
void TextRenderer::onReadRightTag(void) {
    if (countingLines == 0 && measuringWidth == 0) {
        posX = target->widthCells * 8 - lineWidth;
    }
}

// Ignores the size tag (see onReadWaitTag).
asm void TextRenderer::onReadSizeTag(int value) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// TextRenderer::onReadColorTag(ColorType) (0x020a611c): stores the colour only when the text is drawn
void TextRenderer::onReadColorTag(ColorType color) {
    if (countingLines == 0 && measuringWidth == 0) {
        colorIndex = color;
    }
}

// Ignores the ruby begin tag (see onReadWaitTag).
asm void TextRenderer::onReadRubyBeginTag(const Text *text) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Ignores the ruby end tag (see onReadWaitTag).
asm void TextRenderer::onReadRubyEndTag(void) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}

// Does nothing at the end of the message (see onReadWaitTag).
asm void TextRenderer::onTerminate(void) {
    ldrb r1, [r0, #0x94]
    cmp r1, #0
    bx lr
}
