#include "engine/functions.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/initrt.h"

// Knife_Message_RedrawText (0x020a2df4): stores up to four arguments in the renderer, then renders the message of target
// index, through the text object of the getter when the text is an extended one, otherwise by its text id
s32 Knife_Message_RedrawText(s32 index, const s32 *args) {
    Knife::Message::Text text;
    u32 textId;
    s32 i;

    if (data_0217d56c.targets == 0) {
        return 0;
    }
    if (args != 0) {
        for (i = 0; i < 4; i++) {
            data_0217d594.sceneArgs[i] = args[i];
        }
    }
    textId = data_02124970->targets[index].textId;
    if (Knife_Message_i_IsExText(textId) && data_0217d56c.getter != 0) {
        text.clear();
        if (!data_0217d56c.getter->getText(&text, textId, data_0217d56c.language)) {
            return 0;
        }
        return data_0217d594.renderText((const Knife::Message::RenderTarget *)(data_0217d56c.targets + index * 0x68), &text);
    }
    return data_0217d594.renderText((const Knife::Message::RenderTarget *)(data_0217d56c.targets + index * 0x68), textId,
                                    data_0217d56c.language);
}
