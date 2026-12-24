#ifndef KNIFE_MESSAGE_STAFFROLL_H
#define KNIFE_MESSAGE_STAFFROLL_H

#include "engine/functions.h"
#include "knife/message/rendertarget_api.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "sdk/mi/mi_dma.h"
#include "knife/message/text_tokenizer.h"

// Minimal views of Knife::Message::RenderTarget and TextRenderer: only the members the staff roll setup calls.
namespace Knife {
namespace Message {
class RenderTarget;
class TextRenderer {
public:
    BOOL initialize(u32 poolSize);
    s32 renderText(const RenderTarget *target, const u16 *str);
    u8 unk_00[0x98];
    s32 unk_98;
    s32 unk_9c;
};
}
}

// Fields of the staff roll state (data_02180da8) the setup writes
typedef struct StaffRollState {
    /* 00 */ u8 started;
    /* 01 */ u8 finale;
    /* 02 */ u8 unk_02[2];
    /* 04 */ s32 appField5c;
    /* 08 */ s32 appField58;
    /* 0c */ s32 pending;
    /* 10 */ u32 tokenIndex;
    /* 14 */ s32 ready;
    /* 18 */ u32 packedPage; // read by subtask_resourceCtrlCallback
} StaffRollState;

extern StaffRollState data_02180da8;
extern u8 data_02180e24[];
extern u8 data_02180fe0[];
extern u8 data_02180ee0[]; // 16 palette rows of 0x10 bytes
extern const u16 data_021250d4[];
#include "engine/screen_globals.h"
extern const u16 data_021250c8[];
extern const u16 data_021250d0[];
extern s32 OamRing_dmaNo;

extern "C" {
void Vram_SetBankGroupB(u32 a);
void *func_0208e148(u32 size);
void Knife_Message_setPendingPtr(u32 a);
void Knife_Message_RenderTarget_initialize_forBG(Knife::Message::RenderTarget *target, s32 a, s32 b, s32 c, s32 d, s32 e,
                                                 s32 f, s32 g, s32 h, s32 i, const u16 *text);
void subtask_resourceCtrlCallback(void);
void subTask_staffroll_init(void);
}
void subTask_setupBuffer(u32 mode);

#endif
