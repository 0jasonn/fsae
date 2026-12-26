#include "engine/functions.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/initrt.h"

// Knife_Message_RedrawText (0x020a2df4): stores up to four arguments in the renderer, then renders the message of target
// index, through the text object of the getter when the text is an extended one, otherwise by its text id
s32 Knife_Message_RedrawText(s32 index, const s32 *args) {
    Knife::Message::Text text;
    u32 textId;
    s32 i;

    if (exTextState.targets == 0) {
        return 0;
    }
    if (args != 0) {
        for (i = 0; i < 4; i++) {
            messageTextRenderer.sceneArgs[i] = args[i];
        }
    }
    textId = textRenderSceneInfo->targets[index].textId;
    if (Knife_Message_i_IsExText(textId) && exTextState.getter != 0) {
        text.clear();
        if (!exTextState.getter->getText(&text, textId, exTextState.language)) {
            return 0;
        }
        return messageTextRenderer.renderText((const Knife::Message::RenderTarget *)(exTextState.targets + index * 0x68), &text);
    }
    return messageTextRenderer.renderText((const Knife::Message::RenderTarget *)(exTextState.targets + index * 0x68), textId,
                                    exTextState.language);
}
