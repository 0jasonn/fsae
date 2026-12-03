#include "knife/message/rtinfo.h"
#include "knife/message/textrender.h"
#include "knife/message/rendertarget_api.h"
extern ExTextState data_0217d56c;
extern Knife::Message::TextRenderer data_0217d594;
extern const Knife::Message::TextRenderSceneInfo *data_02124970;
void func_0208e188(void *);
// Render-target elements occupy 0x68 bytes. The first vtable slot destroys one
// element without freeing the array that owns it.
struct TargetView {
    virtual void destroy();
    u8 fields[0x64];
};
void Knife_Message_CleanupTextRenderer(void) {
    if (data_0217d56c.targets) {
        for (s32 i = 0; i < data_0217d56c.count; i++) {
            TargetView *target = (TargetView *)data_0217d56c.targets + i;
            Knife_Message_RenderTarget_finalize(target);
            target = (TargetView *)data_0217d56c.targets + i;
            target->destroy();
        }
        func_0208e188(data_0217d56c.targets);
        data_0217d56c.targets = 0;
    }
    data_0217d56c.count = 0;
    data_0217d594.finalize();
    data_02124970 = 0;
    data_0217d56c.language = (Knife::Message::Language)-1;
    data_0217d56c.getter = 0;
}
