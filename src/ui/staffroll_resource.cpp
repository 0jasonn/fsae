#include "engine/functions.h"
#include "knife/message/staffroll.h"

// subtask_resourceCtrlCallback (0x020adff0): uploads the 16 palette rows, then, when the staff roll is ready and a page
// is pending, analyzes the next tokens of the message list into the render target chosen by the packed page value
extern "C" void subtask_resourceCtrlCallback(void) {
    s32 i;
    s32 target;
    u32 packed;
    Knife::Message::TextTokenizer *tokenizer;
    Knife::Message::Token *tokens[0x20];

    for (i = 0; i < 16; i++) {
        MIi_CpuCopyFast(data_02180ee0 + i * 0x10, (void *)(0x5000410 + i * 0x20), 0x10);
    }
    if (data_02180da8.ready == 0) {
        return;
    }
    i = 0;
    data_0217d23c.xBase = i;
    packed = data_02180da8.packedPage >> 8;
    data_0217d23c.unk_e4 = packed + 0x20;
    if (data_02180da8.pending == 0) {
        return;
    }
    target = (packed >> 4) & 0xf;
    tokenizer = (Knife::Message::TextTokenizer *)((u8 *)KnifeApp_getInstance() + 0x44);
    if (data_02180da8.tokenIndex < (u32)tokenizer->tokenCount) {
        do {
            tokens[i] = tokenizer->tokens[data_02180da8.tokenIndex];
            data_02180da8.tokenIndex++;
            if (tokens[i]->isEOL()) {
                break;
            }
            i++;
        } while (i < 0x20);
        Knife_Message_TextRenderer_setTokenListAndAnalyze((Knife::Message::TextRenderer *)data_02180e24,
                                                          (Knife::Message::RenderTarget *)(data_02180fe0 + target * 0x68),
                                                          (void **)tokens, i);
    } else {
        ((Knife::Message::TextRenderer *)data_02180e24)->renderText(
            (Knife::Message::RenderTarget *)(data_02180fe0 + target * 0x68), data_021250d4);
        data_02180da8.ready = i;
    }
    data_02180da8.pending = 0;
}
