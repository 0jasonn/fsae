#ifndef UI_SETUPTEXT_H
#define UI_SETUPTEXT_H

#include "ui/shared_menu_state.h"
#include "knife/message/rtinfo.h"
#include "engine/functions.h"
#include "ui/fileselui_view.h"
#include "ui/modeselui_view.h"
#include "ui/file_selection_buffers.h"

extern "C" {
u32 knife_GetFontStrWidth_04c2e0(s32 msgId, u8 flag, void *work);
void modeSelUIView_setupTextRender(ModeSelUIView *self);
}
void Knife_Message_CleanupTextRenderer(void);

extern UIViewTextTarget viewTextTargets[];
extern Knife::Message::TextRenderSceneInfo viewTextSceneInfo;

namespace Knife {
namespace Message {
s32 SetupTextRenderer(const TextRenderSceneInfo *info, Language language, IExTextGetter *getter); // 0x020a2b14
}
}

#endif
