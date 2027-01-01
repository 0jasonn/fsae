#ifndef KNIFE_MESSAGE_STAFFROLL_H
#define KNIFE_MESSAGE_STAFFROLL_H

#include "engine/functions.h"
#include "knife/message/rendertarget_api.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "sdk/mi/mi_dma.h"
#include "knife/message/text_tokenizer.h"
#include "knife/message/textrender.h"
#include "engine/gz_memory.h"
#include "sdk/gx/vram_bank_bits_api.h"
#include "knife/message/message_classes.h"
#include "knife/message/rendertarget.h"

extern Knife::Message::TextRenderer staffRollTextRenderer;
extern Knife::Message::RenderTarget staffRollRenderTargets[];
extern u16 staffRollPaletteRows[]; // 16 palette rows of 8 colors
#include "engine/screen_globals.h"
#include "sdk/gx/gx.h"

extern "C" {
void Knife_Message_setPendingPtr(u32 a);
void subtask_resourceCtrlCallback(void);
void subTask_staffroll_init(void);
}
void subTask_setupBuffer(u32 mode);

#endif
