#ifndef KNIFE_SUBTASK_SUBTASK_H
#define KNIFE_SUBTASK_SUBTASK_H

#include "types.h"
#include "engine/screen_globals.h"
#include "knife/message/rendertarget_api.h"
#include "engine/subtask_status.h"

void subtask_dma_oam(void);
#include "sdk/gx/gx_oam.h"

// Cell animation object (NNSG2dCellAnimation); only the field read by the OAM link code is named.
typedef struct NNSG2dCellAnimation {
    u8 unk_00[0x30];
    s32 cellRef; // 0x30
} NNSG2dCellAnimation;

typedef enum GXOamShape { GXOamShape_DUMMY } GXOamShape; // values not known yet, passed as raw bits
typedef enum GXOamEffect { GXOamEffect_DUMMY } GXOamEffect; // values not known yet, ORed into attr0/attr1

// SUBTASK_PLAYER_WORK (the per-player status block filled by GetSubtaskPlayerStatus) is declared in engine/subtask_status.h.

extern SubtaskStatusSlot data_0217d0ec[];
extern SubtaskStatusSlot data_0217d104; // data_0217d0ec[1], reached through its own pool word
extern SubtaskStatusSprite data_0217a41c[];
extern u8 data_0212c4c0; // counts the vertical blanks of the subtask screen (subtask_vblank)

// Object info block (OBJInfo, passed to subTask_free_objinfo). Only the pointer slots are named.
typedef struct OBJInfo {
    void *block00;
    u32 unk_04;
    void *block08;
    u32 unk_0c;
    void *block10;
    u32 unk_14;
    void *block18;
    u32 unk_1c;
    void *block20;
} OBJInfo;

// Calls into the rest of the ARM9 image that engine/functions.h does not declare yet (original C++ signatures).
void set_bg_char_8_16(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize);
void set_bg_char_16_16(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize);
void set_bg_char_8_8(u8 *buf, s32 x, s32 y, u16 palette, u16 charSize);
void set_bg_pal_xywh(u8 *buf, s32 x, s32 y, s32 w, s32 h, u16 palette);
void subtask_draw_total_ruppy(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_medal(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_daikaitengiri(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_mastersword(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_kazenosinden(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_tokinoshinden(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_shuurenjo(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_draw_mori_key(s32 a, s32 b, u32 mode, u8 *buf);
void subtask_redraw_text(s32 index); // 0x0209cf68: Knife_Message_RedrawText with no argument list
s32 subtask_draw_status_wallpaper(s32 layoutMode, s32 drawMode);
extern "C" void subtask_draw_player_status(u8 *bgBuffer, u8 *paletteBuffer, SUBTASK_PLAYER_WORK *status, s32 offset, u16 mode);
BOOL subtask_draw_oam_you(s32 x, s32 y, s32 palette, GXOamAttr *attr);
s32 subtask_draw_oam_link(s32 x, s32 y, NNSG2dCellAnimation *anim, GXOamAttr *attr, s32 step);
void subTask_free_objinfo(OBJInfo *info);
void subTask_free_slot(s32 index);
void subTask_setupBuffer(u32 mode);
BOOL subtask_draw_oam(s32 x, s32 y, s32 charNo, s32 palette, GXOamShape shape, GXOamAttr *attr);
BOOL subtask_draw_oam_eff(s32 x, s32 y, s32 charNo, s32 palette, GXOamShape shape, GXOamAttr *attr, GXOamEffect effect);
void subTaskSendStop(void);
void subTaskSendStopScr(s16 index); // 0x0209da54
void Knife_Message_CleanupTextRenderer(void);

// Not named yet (dsd names, plain C linkage).
extern "C" void func_0209bee4(void);
extern "C" s32 func_020c40a4(void *oam, s32 a1, s32 a2, s32 a3, s32 *pos, s32 a5, s32 a6);
void subTaskSendScr(s16 index, void *data, u32 offset, u32 size);

#endif
