#include "knife/message/rtinfo.h"
#include "knife/message/textrender.h"
#include "knife/message/rendertarget_api.h"
extern Knife::Message::TextRenderer messageTextRenderer;
// Render-target elements occupy 0x68 bytes. The first vtable slot destroys one
// element without freeing the array that owns it.
struct TargetView {
    virtual void destroy();
    u8 fields[0x64];
};
void Knife_Message_CleanupTextRenderer(void) {
    if (exTextState.targets) {
        for (s32 i = 0; i < exTextState.count; i++) {
            TargetView *target = (TargetView *)exTextState.targets + i;
            Knife_Message_RenderTarget_finalize(target);
            target = (TargetView *)exTextState.targets + i;
            target->destroy();
        }
        GlobalFree(exTextState.targets);
        exTextState.targets = 0;
    }
    exTextState.count = 0;
    messageTextRenderer.finalize();
    textRenderSceneInfo = 0;
    exTextState.language = (Knife::Message::Language)-1;
    exTextState.getter = 0;
}
