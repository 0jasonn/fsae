#ifndef UI_SETUPTEXT_H
#define UI_SETUPTEXT_H

#include "ui/shared_menu_state.h"
#include "knife/message/rtinfo.h"
#include "engine/functions.h"
#include "ui/fileselui_view.h"
#include "ui/modeselui_view.h"
#include "ui/file_selection_buffers.h"

// One text target of a UI view (0x34 bytes): where the text is drawn in the cell buffer
typedef struct UIViewTextTarget {
    s32 msgId;       // 0x00
    u8 unk_04[4];
    u8 *cellBase;    // 0x08: cell buffer + cellIndex * 0x20
    s32 cellIndex;   // 0x0c
    s32 column;      // 0x10: first column of the text (cells)
    s32 row;         // 0x14
    s32 height;      // 0x18
    u8 unk_1c[8];
    s16 offsetX;     // 0x24: pixel offset inside the first cell
    s16 offsetY;     // 0x26
    u8 unk_28[0x0c];
} UIViewTextTarget;

extern "C" {
u32 knife_GetFontStrWidth_04c2e0(s32 msgId, u8 flag, void *work);
void modeSelUIView_setupTextRender(ModeSelUIView *self);
}
void Knife_Message_CleanupTextRenderer(void);

extern UIViewTextTarget viewTextTargets[];
extern u8 viewTextSceneInfo[];

namespace Knife {
namespace Message {
s32 SetupTextRenderer(const TextRenderSceneInfo *info, Language language, IExTextGetter *getter); // 0x020a2b14
}
}

#endif
