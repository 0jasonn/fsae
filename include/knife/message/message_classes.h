#ifndef KNIFE_MESSAGE_MESSAGE_CLASSES_H
#define KNIFE_MESSAGE_MESSAGE_CLASSES_H

// Knife::Message classes: text renderer, text reader, selection dialog, pictogram.
// Layouts follow the matched code; only the fields the functions use are named.

#include "engine/functions.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/rendertarget.h"
#include "knife/message/pictogram.h"

namespace Knife {
namespace Message {

// Knife::Message::TextRenderer. Two interface bases: IAppInfoGetter at +0 and ITokenAnalyzer at +4 (the tokens analyze
// through the second). The tokenizer is embedded at +0x0c.
class TextRenderer : public IAppInfoGetter, public ITokenAnalyzer {
public:
    TextRenderer();
    virtual s32 getVariable(int index) const;
    virtual void getPlayerName(int index, Text *text) const;
    virtual ~TextRenderer();
    virtual void onReadPlainText(const Text *text);
    virtual void onReadNewLine(void);
    virtual void onReadWaitTag(int value);
    virtual void onReadAutoTag(int value);
    virtual void onReadSyncTag(void);
    virtual void onReadNextTag(u32 value);
    virtual void onReadSelectTag(void);
    virtual void onReadTextSETag(Voice voice);
    virtual void onReadPictTag(Pictogram pictogram);
    virtual void onReadButtonTag(Button button);
    virtual void onReadBlankTag(int value);
    virtual void onReadCenterTag(void);
    virtual void onReadRightTag(void);
    virtual void onReadSizeTag(int value);
    virtual void onReadColorTag(ColorType color);
    virtual void onReadRubyBeginTag(const Text *text);
    virtual void onReadRubyEndTag(void);
    virtual void onTerminate(void);

    BOOL initialize(u32 poolSize);                                                      // 0x020a4ff0
    void finalize(void);                                                                // 0x020a507c
    void setMainPictogramRenderer(PictogramRenderer *renderer);                         // 0x020a510c
    void setSubPictogramRenderer(PictogramRenderer *renderer);                          // 0x020a5114
    void setScreenBuffer(void *buffer, bool isObj, s32 index);                          // 0x020a511c
    s32 renderText(const RenderTarget *target, u32 textId, Language language);          // 0x020a5138
    s32 renderText(const RenderTarget *target, const u16 *str);                         // 0x020a5184
    s32 renderText(const RenderTarget *target, const Text *text);                       // 0x020a51c8
    s32 renderTokens(const RenderTarget *target, void **list, s32 count);               // 0x020a520c
    s32 analyzeAllTokens(const RenderTarget *target);                                   // 0x020a5220
    s32 getNumberOfTokens(void) const;                                                  // 0x020a5340
    Token *getToken(s32 index) const;                                                   // 0x020a5354
    void resetContext(void);                                                            // 0x020a536c
    s32 countTotalLines(void);                                                          // 0x020a5384
    s32 calcCurrentLineWidth(s32 index);                                                // 0x020a5410
    s32 calcTextWidth(const Text *text) const;                                          // 0x020a54bc
    s32 renderPictogram(PictogramID id);                                                // 0x020a5570
    s32 renderBGText(const RenderTarget *target);                                       // 0x020a55d0
    s32 renderOBJText(const RenderTarget *target);                                      // 0x020a5740
    s32 renderNothing(const RenderTarget *target);                                      // 0x020a58ac
    void clearCanvas(u8 value);                                                         // 0x020a58b4
    static s32 getBgMode(s32 isMain);                                                   // 0x020a58d0
    void *getScreenAddress(s32 isMain, s32 index, s32 bgMode, s32 x, s32 y) const;      // 0x020a590c
    void *getScreenBuffer(s32 isMain, s32 index) const;                                 // 0x020a59ac
    static u32 getBgKind(s32 index, s32 bgMode);                                        // 0x020a5a44
    static s32 getScreenWidth(s32 isMain, s32 index);                                   // 0x020a5a58

    u8 initialized;            // 0x08
    u8 unk_09[3];
    TextTokenizer tokenizer;   // 0x0c: 0x3c bytes
    void *pool;                // 0x48: memory pool of the tokenizer
    u32 poolSize;              // 0x4c
    s32 sceneArgs[4];          // 0x50: the arguments of the text on screen (Knife_Message_RedrawText)
    const RenderTarget *target; // 0x60: target of the current analyze
    PictogramRenderer *pictogramRenderers[2]; // 0x64
    void *screenBuffer[8];     // 0x6c
    void **tokenList;          // 0x8c: token list when set, otherwise the tokenizer's list
    s32 tokenListCount;        // 0x90
    u8 countingLines;                 // 0x94
    u8 measuringWidth;                 // 0x95
    s32 charSpacing;                // 0x98
    s32 lineSpacing;                // 0x9c
    s32 lineCount;                // 0xa0
    s32 currentLine;                // 0xa4: cleared by resetContext
    s32 lineWidth;                // 0xa8
    s32 maxLineWidth;                // 0xac
    s32 posX;                // 0xb0: cleared by resetContext
    s32 posY;                // 0xb4: cleared by resetContext
    s32 colorIndex;                // 0xb8: cleared by resetContext
};

}
}

extern Knife::Message::TextRenderer messageTextRenderer;

#endif
