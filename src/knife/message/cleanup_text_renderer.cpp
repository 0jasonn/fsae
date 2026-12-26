#include "knife/message/rtinfo.h"
#include "knife/message/textrender.h"
#include "knife/message/rendertarget_api.h"
extern Knife::Message::TextRenderer data_0217d594;
void func_0208e188(void *);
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
        func_0208e188(exTextState.targets);
        exTextState.targets = 0;
    }
    exTextState.count = 0;
    data_0217d594.finalize();
    data_02124970 = 0;
    exTextState.language = (Knife::Message::Language)-1;
    exTextState.getter = 0;
}
