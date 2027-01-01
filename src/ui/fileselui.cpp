#include "global.h"
#include "engine/cell_to_oams.h"
#include "engine/functions.h"
#include "engine/nns_g2d.h"
#include "engine/oam_ring.h"
#include "engine/res_chunk_b_api.h"
#include "engine/res_player_api.h"
#include "engine/screen_globals.h"
#include "game/bg_info.h"
#include "game/clamp_api.h"
#include "knife/app/knife_app.h"
#include "knife/message/addoam.h"
#include "knife/message/gamestart.h"
#include "knife/subtask/dialog_block.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_data.h"
#include "knife/subtask/subtask_dialog.h"
#include "sdk/gx/g2.h"
#include "sdk/gx/vram_group.h"
#include "ui/fileselui.h"
#include "ui/fileselui_view.h"
#include "ui/groupselectuiview.h"
#include "ui/oam_entry.h"
#include "ui/view_motion.h"
#include "ui/widget/baseduiview.h"
#include "ui/widget/ctrl_loadbg.h"
#include "ui/widget/uiobject.h"
#include "actor/object/itemget_message.h"

// The common part of the file select screens: the dialogs, the loading of the subtask resources, UIObject, basedUIView
// and fileSelUIViewCtrl, the controller of the screens. The layout constants of all the screens stand here too.

// Panels: shown position and offset while hidden, duration of the moves
extern const s32 sTopPanelPos[2] = {255, 0};
extern const s32 sListPanelPos[2] = {24, 180};
extern const s32 sViewLeaveFrames = 20;

extern const s32 uiWaitDialog_position[2] = {224, 192};
extern const UIPos2 playStyleSel_slidePositionTable[2] = {{128, 64}, {128, 120}};
extern const UIPos2 playStyleSel_cursorPosTable[2] = {{40, 65}, {40, 121}};

// The dialogs: style, text and sound
extern const DialogSpec dialogSpecTable[16] = {
    {0x17, 0x7d9, 0x40}, {0x17, 0x7db, 0x40}, {0x17, 0x7da, 0x40}, {0x27, 0x7de, 0x3e}, {0x07, 0x7dd, 0x40},
    {0x07, 0x7df, 0x40}, {0x07, 0x7e0, 0x40}, {0x27, 0x7e1, 0x3e}, {0x27, 0x7e2, 0x3e}, {0x17, 0x84e, 0x3e},
    {0x17, 0x849, 0x3e}, {0x17, 0x84a, 0x3e}, {0x17, 0x7f0, 0x40}, {0x17, 0x7f2, 0x3e}, {0x17, 0x7f5, 0x3e},
    {0x07, 0x7f7, 0x3e},
};

extern const s32 sListPanelHiddenY = 24;
extern const s32 sViewMoveFrames = 20;
extern const s32 sTopPanelHiddenY = -32;

extern const UIPos2 groupCreate_slidePositionTable[2] = {{128, 64}, {128, 120}};
extern const UIPos2 groupCreate_cursorPosTable[2] = {{32, 65}, {32, 121}};
extern const UIPos2 modeSelRemoveYesNoPos[2] = {{84, 112}, {172, 112}};
extern const UIPos2 modeSelRemoveCursorPos[2] = {{48, 113}, {136, 113}};

extern const s32 sPanelMoveFrames = 12;
extern const s32 sPanelLeaveFrames = 12;

extern const RoomRowPos groupSelCursorPos[4] = {{40, 48}, {40, 88}, {40, 128}, {40, 168}};
extern const UIPos2 fileSelLabelPos[3] = {{44, 48}, {44, 96}, {44, 144}};
extern const UIPos2 fileSelTitlePos = {0, 0};
extern const UIPos2 fileSelCursorPos[3] = {{9, 29}, {9, 77}, {9, 125}};
extern const UIPos2 fileSelRowPos[3] = {{24, 30}, {24, 78}, {24, 126}};
extern const UIPos2 modeSelButtonPos[3] = {{128, 96}, {84, 136}, {172, 136}};
extern const UIPos2 modeSel_cursorPosTable[3] = {{40, 97}, {48, 137}, {136, 137}};

// subtask_dialogCreate (0x020ac038, provisional name): shows the dialog id. The message is drawn into the screen and
// character buffers (the BG0 ones of the sub screen when NULL), with the palette of the dialog and its sound
void subtask_dialogCreate(s32 id, u32 requestFlags, void *chars, void *screen) {
    u8 *charBase;
    u16 *palette;

    if (chars != NULL) {
        charBase = (u8 *)chars;
        subtaskDialog.charsExternal = 1;
    } else {
        charBase = (u8 *)G2S_GetBG0CharPtr() + 0x400;
        subtaskDialog.charsExternal = 0;
    }
    if (screen != NULL) {
        subtaskDialog.screenExternal = 1;
    } else {
        screen = (void *)G2S_GetBG0ScrPtr();
        subtaskDialog.screenExternal = 0;
    }
    MI_CpuFill(&subtaskDialog.scrn, 0, sizeof(KnifeMsgScrn));
    subtaskDialog.scrn.screenBuffer = (u16 *)screen;
    subtaskDialog.scrn.charBase = charBase;
    subtaskDialog.scrn.charInfo = 0xe020;
    subtaskDialog.scrn.appWork = &KnifeApp_getInstance()->screenTokenizer;
    subtaskDialog.scrn.styleFlags = 0xe7;
    subtaskDialog.scrn.layoutFlags = 0x11;
    subtaskDialog.scrn.unk_15 = 1;
    subtaskDialog.scrn.lineHeight = 2;
    subtaskDialog.scrn.paletteSel = 0xf;
    subtaskDialog.scrn.unk_18[0] = 6;
    subtaskDialog.scrn.unk_18[1] = 0xa;
    subtaskDialog.scrn.unk_18[2] = 0;
    subtaskDialog.scrn.widthPx = 0xf0;
    *(u32 *)&subtaskDialog.scrn.unk_1d[3] = 1;
    subtaskDialog.scrn.requestFlags = requestFlags;
    switch (dialogSpecTable[id].style >> 4) {
    case 0:
        palette = (u16 *)0x05000400;
        palette[0xe1] = 0xcd0;
        palette[0xe2] = 0xcd6;
        palette[0xe3] = 0xcfc;
        palette[0xe4] = 0xd1f;
        palette[0xe5] = 0x2f1f;
        palette[0xe9] = 0xc91;
        palette[0xea] = 0xc98;
        palette[0xeb] = 0xc9e;
        break;
    case 1:
        palette = (u16 *)0x05000400;
        palette[0xe1] = 0x4863;
        palette[0xe2] = 0x6524;
        palette[0xe3] = 0x7e44;
        palette[0xe4] = 0x7f25;
        palette[0xe5] = 0x7fb5;
        break;
    case 2:
        palette = (u16 *)0x05000400;
        palette[0xe1] = 0xdc3;
        palette[0xe2] = 0xec9;
        palette[0xe3] = 0xf6c;
        palette[0xe4] = 0xfac;
        palette[0xe5] = 0x4ff8;
        break;
    }
    palette = (u16 *)0x05000400;
    palette[0xee] = 0x7fff;
    palette[0xef] = 0xc63;
    knife_MakeMsgScreen(dialogSpecTable[id].textId, &subtaskDialog.scrn);
    getDialogXYZWH(&subtaskDialog.tileX, &subtaskDialog.tileY, &subtaskDialog.tileWidth,
                   &subtaskDialog.tileHeight, dialogSpecTable[id].textId, &subtaskDialog.scrn);
    SoundReq(dialogSpecTable[id].sound);
    subtaskDialog.vramSlot = *(u32 *)data_02117e60;
    *(volatile u32 *)data_02117e60 = 0;
    if (subtaskDialog.charsExternal != 0) {
        DC_FlushRange(chars, 0x3000);
        subTaskSendBgChar(0, chars, 0x400, 0x3000);
    }
    if (subtaskDialog.screenExternal != 0) {
        DC_FlushRange(chars, 0x600);
        subTaskSendScr(0, screen, 0, 0x600);
    }
}

// subtask_dialogDelete (0x020ac308): clears the tiles of the dialog rectangle and sends the screen buffer if dirty
void subtask_dialogDelete(void) {
    u16 *screen = subtaskDialog.scrn.screenBuffer;
    u32 y;
    u32 x;

    for (y = 0; y < subtaskDialog.tileHeight; y++) {
        for (x = 0; x < subtaskDialog.tileWidth; x++) {
            screen[(subtaskDialog.tileX + x) + ((subtaskDialog.tileY + y) << 5)] = 0;
        }
    }
    if (subtaskDialog.screenExternal != 0) {
        DC_FlushRange(screen, 0x600);
        subTaskSendScr(0, screen, 0, 0x600);
        subtaskDialog.screenExternal = 0;
    }
    *(u32 *)data_02117e60 = subtaskDialog.vramSlot;
}

// Loading of the subtask resources into the BG and OBJ structures (module initload).

// The subtask data helpers (C++ linkage)
s32 _get_subtask_data_lang(s32 index);
s32 _get_subtask_data_size_lang(s32 index);

// getResourceData(unsigned long, unsigned char) (0x020ac3d0): pointer to the entry in the table
extern "C" void *getResourceData(u32 id, u8 lang);
void *getResourceData(u32 id, u8 lang) {
    if (lang != 0) {
        return (u8 *)subtaskLangData + _get_subtask_data_lang(id);
    }
    return (u8 *)subtaskDataTable + _get_subtask_data(id);
}

// getResourceSize(unsigned long, unsigned char) (0x020ac40c): size of the entry, language table when lang is set
extern "C" u32 getResourceSize(u32 id, u8 lang);
u32 getResourceSize(u32 id, u8 lang) {
    if (lang != 0) {
        return _get_subtask_data_size_lang(id);
    }
    return _get_subtask_data_size(id);
}

// initBgWithLoadVram (0x020ac428): loads the character (through initBgCharWithLoadVram), palette and screen data of
// a BG layer. flags bit 1 frees the palette buffer, bit 2 the screen buffer (bit 1 of the character load frees the
// character).
void initBgWithLoadVram(BGInfo *bg, u32 layer, s32 charIndex, s32 palIndex, s32 scrIndex, u32 flags) {
    if (charIndex != -1) {
        initBgCharWithLoadVram(bg, layer, charIndex, 0, flags);
    }
    if (palIndex != -1) {
        u8 kind;
        u32 id;
        u32 size;

        kind = (u8)((u32)palIndex >> 31);
        id = (u32)palIndex & 0x7fffffff;
        size = getResourceSize(id, kind);
        bg->palBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), bg->palBuf, size);
        NNS_G2dGetUnpackedPaletteData(bg->palBuf, &bg->palChunk);
        DC_FlushRange(bg->palChunk->pRawData, bg->palChunk->szByte);
        subTaskSendBgPlt(bg->palChunk->pRawData, 0, bg->palChunk->szByte);
        if ((flags & 2) != 0) {
            GlobalFree(bg->palBuf);
            bg->palBuf = 0;
            bg->palChunk = 0;
        }
    }
    if (scrIndex != -1) {
        u32 id;
        u8 kind;
        u32 size;
        void *buf;

        kind = (u8)((u32)scrIndex >> 31);
        id = (u32)scrIndex & 0x7fffffff;
        size = getResourceSize(id, kind);
        buf = EL_GetGlobalAdr(size, 0x20);
        bg->scrBuf = buf;
        MIi_CpuCopyFast(getResourceData(id, kind), buf, size);
        NNS_G2dGetUnpackedScreenData(bg->scrBuf, &bg->scrChunk);
        DC_FlushRange((u8 *)bg->scrChunk->rawData, bg->scrChunk->szByte);
        subTaskSendBgChar((s16)layer, (u8 *)bg->scrChunk->rawData, 0, bg->scrChunk->szByte);
        if ((flags & 4) != 0) {
            GlobalFree(bg->scrBuf);
            bg->scrBuf = 0;
            bg->scrChunk = 0;
        }
    }
}

// initBgCharWithLoadVram (0x020ac594): loads character data of a resource, sends it to VRAM, optionally frees it
void initBgCharWithLoadVram(BGInfo *bg, u32 layer, s32 index, u32 offset, u32 freeFlag) {
    u32 size;
    void *buf;
    void *data;
    u8 kind;
    u32 id;

    if (index == -1) {
        return;
    }
    kind = (u8)((u32)index >> 31);
    id = (u32)index & 0x7fffffff;
    size = getResourceSize(id, kind);
    buf = EL_GetGlobalAdr(size, 0x20);
    bg->charBuf = buf;
    data = getResourceData(id, kind);
    MIi_CpuCopyFast(data, buf, size);
    NNS_G2dGetUnpackedBGCharacterData(bg->charBuf, &bg->charChunk);
    DC_FlushRange(bg->charChunk->pRawData, bg->charChunk->szByte);
    subTaskSendBgChar((s16)layer, bg->charChunk->pRawData, offset, bg->charChunk->szByte);
    if ((freeFlag & 1) == 0) {
        return;
    }
    GlobalFree(bg->charBuf);
    bg->charBuf = 0;
    bg->charChunk = 0;
}

// initScrWithLoad (0x020ac64c): copies a screen resource into a new 0x20-aligned buffer and reads its chunk
void initScrWithLoad(BGInfo *bg, u32 unused, s32 index) {
    u32 size;
    void *buf;
    void *data;
    u8 kind;
    u32 id;

    if (index == -1) {
        return;
    }
    kind = (u8)((u32)index >> 31);
    id = (u32)index & 0x7fffffff;
    size = getResourceSize(id, kind);
    buf = EL_GetGlobalAdr(size, 0x20);
    bg->scrBuf = buf;
    data = getResourceData(id, kind);
    MIi_CpuCopyFast(data, buf, size);
    NNS_G2dGetUnpackedScreenData(bg->scrBuf, &bg->scrChunk);
}

// initObjWithLoadVram (0x020ac6b0): loads the object character data (index1; size1 -1 takes the chunk size) and the
// object palette data (index2; size2 -1 takes the chunk size) and sends them to VRAM
#pragma opt_propagation off
void initObjWithLoadVram(OBJInfo *obj, s32 index1, u32 size1, s32 index2, u32 size2) {
    u32 size;
    u8 kind;
    u32 id;
    void *buf;
    u32 length = size2;

    if (index1 != -1) {
        kind = (u8)((u32)index1 >> 31);
        id = (u32)index1 & 0x7fffffff;
        size = getResourceSize(id, kind);
        buf = EL_GetGlobalAdr(size, 0x20);
        obj->charBuf = buf;
        MIi_CpuCopyFast(getResourceData(id, kind), buf, size);
        NNS_G2dGetUnpackedCharacterData(obj->charBuf, &obj->charChunk);
        if (size1 == -1) {
            size1 = obj->charChunk->szByte;
        }
        DC_FlushRange(obj->charChunk->pRawData, size1);
        subTaskSendObjChar(obj->charChunk->pRawData, 0, size1);
    }
    if (index2 != -1) {
        u32 id; // a local of this block gives the original's registers

        kind = (u8)((u32)index2 >> 31);
        id = (u32)index2 & 0x7fffffff;
        size = getResourceSize(id, kind);
        obj->palBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->palBuf, size);
        NNS_G2dGetUnpackedPaletteData(obj->palBuf, &obj->palChunk);
        if (length == -1) {
            length = obj->palChunk->szByte;
        }
        DC_FlushRange(obj->palChunk->pRawData, length);
        subTaskSendObjPlt(obj->palChunk->pRawData, 0, length);
    }
}
#pragma opt_propagation reset

// initCellAnimation (0x020ac7dc): loads the cell data of two resources. index1 takes a 16-bit id, index2 a 31-bit id;
// the top bit of each selects the second resource table. -1 skips a resource.
void initCellAnimation(OBJInfo *obj, s32 index1, s32 index2) {
    if (index1 != -1) {
        u32 size;
        u8 kind;
        u32 id;

        kind = (u8)((u32)index1 >> 31);
        id = (u16)index1;
        size = getResourceSize(id, kind);
        obj->cellBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->cellBuf, size);
        NNS_G2dGetUnpackedCellBank(obj->cellBuf, &obj->cellBank);
    }
    if (index2 == -1) {
        return;
    }
    {
        u32 size;
        u32 id;
        u8 kind;

        kind = (u8)((u32)index2 >> 31);
        id = (u32)index2 & 0x7fffffff;
        size = getResourceSize(id, kind);
        obj->animBuf = EL_GetGlobalAdr(size, 0x20);
        MI_CpuCopy8(getResourceData(id, kind), obj->animBuf, size);
        NNS_G2dGetUnpackedAnimBank(obj->animBuf, &obj->animBank);
    }
}

// clamp_s8(signed char&, signed char, signed char) (0x020ac898): limits the byte to [low, high]
void clamp_s8(signed char &value, signed char low, signed char high) {
    if (value < low) {
        value = low;
        return;
    }
    if (value > high) {
        value = high;
    }
}

// UIObject, the sprite object of the menus (names from the debug build): its setup, per-frame update, moves with the
// liner, ease-in and ease-out curves, and drawing of its cell animation into the OAM buffer.

// addOamUiObj (0x020ac8b4): renders the cell animation of a UIObject into the OAM buffer (oam entries, size = buffer
// size), applies the object priority, works out the bounding box of the entries and pushes them to the OAM ring unless
// the box is off screen. Returns the number of entries.
u32 addOamUiObj(GXOamAttr *oam, u32 size, UIObject *obj) {
    u32 count;

    if (obj->visible == 0) {
        return 0;
    }
    if (obj->blinking != 0 && obj->frameCounter < 0x3c) {
        return 0;
    }
    count = NNS_G2dMakeCellToOams(oam, (u16)size, obj->cellPlayer->cell, NULL,
                            (const NNSG2dFVec2 *)&obj->pos.x, 0, 0);
    for (s32 i = 0; i < (s32)count; i++) {
        GXOamAttr *entry = &oam[i];
        entry->attr2 = (entry->attr2 & ~0xc00) | (obj->priority << 10);
    }
    UiOamSize table[12] = {{8, 8},   {16, 16}, {32, 32}, {64, 64}, {16, 8},  {32, 8},
                           {32, 16}, {64, 32}, {8, 16},  {8, 32},  {16, 32}, {32, 64}};
    const UiOamWord *first = (const UiOamWord *)oam;
    u32 index = first->shape * 4 + first->size;
    const UiOamSize *sizes = table;
    s32 left = first->x;
    s32 top = first->y;
    s32 right = table[index].w + left;
    s32 bottom = sizes[index].h + top;

    for (s32 i = 1; i < (s32)count; i++) {
        if (left > ((const UiOamWord *)&oam[i])->x) {
            left = ((const UiOamWord *)&oam[i])->x;
        }
        if (right > ((const UiOamWord *)&oam[i])->x + table[index].w) {
            right = ((const UiOamWord *)&oam[i])->x + table[index].w;
        }
        if (top > ((const UiOamWord *)&oam[i])->y) {
            top = ((const UiOamWord *)&oam[i])->y;
        }
        if (bottom < ((const UiOamWord *)&oam[i])->y + table[index].h) {
            bottom = ((const UiOamWord *)&oam[i])->y + table[index].h;
        }
    }
    if (right < 0 || left >= 0x100) {
        return 0;
    }
    top = top % 256;
    bottom = bottom % 256;
    if (top >= 0xc0 && top <= 0xff && right >= 0xc0 && bottom <= 0xff) {
        return 0;
    }
    if (obj->pos.y >> 12 > 0xc0) {
        if (bottom < 0xc0) {
            return 0;
        }
    }
    if (count != 0) {
        OamRing_Push((OamRing *)&screenResources, (const OamRecord *)oam, (s32)count);
    }
    return count;
}

// calc_liner, calc_easeIn and calc_easeOut (names from the debug build) return the interpolated pair by value (ABI: the
// hidden result pointer is the first argument, the same as UIObjectCalcFunc in ui/widget/uiobject.h).

extern const s16 sinCosTable[][2]; // easing table: the first value of each row is used by the ease curves

// Linear interpolation of from and to by ratio (0x1000 is the end)
UIPos2 calc_liner(const s32 *from, const s32 *to, s32 ratio) {
    UIPos2 result;
    s32 weight = ratio >> 3;
    s32 toX = to[0];
    s32 toY = to[1];

    result.x = (from[0] * (0x200 - weight) + toX * weight) >> 9;
    result.y = (from[1] * (0x200 - weight) + toY * weight) >> 9;
    return result;
}

// Ease-in curve: the ratio is pulled back by the table value, then interpolated as in calc_liner
UIPos2 calc_easeIn(const s32 *from, const s32 *to, s32 ratio) {
    UIPos2 result;
    s32 weight;

    weight = ratio + (((s16)sinCosTable[(ratio << 3) >> 4][0] * (s16)-0x517) >> 12);
    weight >>= 3;
    result.x = (from[0] * (0x200 - weight) + to[0] * weight) >> 9;
    result.y = (from[1] * (0x200 - weight) + to[1] * weight) >> 9;
    return result;
}

// Ease-out curve: the same as calc_easeIn with the table value added
UIPos2 calc_easeOut(const s32 *from, const s32 *to, s32 ratio) {
    UIPos2 result;
    s32 weight;

    weight = ratio + (((s16)sinCosTable[(ratio << 3) >> 4][0] * (s16)0x517) >> 12);
    weight >>= 3;
    result.x = (from[0] * (0x200 - weight) + to[0] * weight) >> 9;
    result.y = (from[1] * (0x200 - weight) + to[1] * weight) >> 9;
    return result;
}

// UIObject::init(unsigned char) (0x020acbf4): clears the object, stores the kind, sets the active flags, liner curve
void UIObject_init(UIObject *self, u8 kind) {
    MI_CpuFill8(self, 0, sizeof(UIObject));
    self->kind = kind;
    self->visible = 1;
    self->calcFunc = calc_liner;
    self->priority = 1;
}

// UIObject::update() (0x020acc2c): advances the move, the frame counter (wraps after 0x77) and the attached animation
extern "C" void UIObject_update(UIObject *self);
void UIObject_update(UIObject *self) {
    if (self->durationFP != 0) {
        UIObject_updateMovePos(self, 0x1000);
    }
    ++self->frameCounter;
    if (self->frameCounter > 0x77) {
        self->frameCounter = 0;
    }
    if (self->cellPlayer == NULL) {
        return;
    }
    NNS_G2dTickCellAnimation(self->cellPlayer, self->scale);
}

// UIObject::updateTime(long) (0x020acc7c): adds step to the elapsed time, returns TRUE once the duration is reached
BOOL UIObject_updateTime(UIObject *self, s32 step) {
    self->elapsed += step;
    if (self->elapsed >= self->durationFP) {
        self->elapsed = self->durationFP;
        return TRUE;
    }
    return FALSE;
}

// UIObject::movePos (0x020acca0): starts a move from the current position to (x, y) over duration frames
void UIObject_movePos(UIObject *self, s32 x, s32 y, s32 duration, AnimationCurve curve) {
    self->fromX = self->pos.x;
    self->fromY = self->pos.y;
    self->toX = x;
    self->toY = y;
    self->durationFP = duration << 12;
    self->elapsed = 0;
    switch (curve) {
    case ANIMATION_CURVE_LINER:
        self->calcFunc = calc_liner;
        break;
    case ANIMATION_CURVE_EASE_IN:
        self->calcFunc = calc_easeIn;
        break;
    case ANIMATION_CURVE_EASE_OUT:
        self->calcFunc = calc_easeOut;
        break;
    case ANIMATION_CURVE_NONE:
        break;
    }
}

// The interpolation functions return the two coordinates by value (see calc_liner above).
BOOL UIObject_updateMovePos(UIObject *self, s32 step) {
    BOOL finished;
    s32 ratio;

    finished = UIObject_updateTime(self, step);
    ratio = UIObject_getDurationRatio(self);
    UIPos2 result = self->calcFunc(&self->fromX, &self->toX, ratio);
    self->pos = result;
    return finished;
}

// UIObject::getDurationRatio (0x020acd74): progress of the move as 0..0x1000, or 0x1000 when no move is running
s32 UIObject_getDurationRatio(const UIObject *self) {
    if (self->durationFP == 0) {
        return 0x1000;
    }
    return _s32_div_f(self->elapsed, self->durationFP >> 12);
}

// basedUIView::initialize (0x020acd98): empty stack, no parent
void basedUIView::vfunc0(void) {
    viewId = 7;
    parent = NULL;
    stackIndex = 0;
}

// basedUIView::setRootView (0x020acdb0): the root view becomes the bottom of the stack and is entered
void basedUIView_setRootView(basedUIView *self, basedUIView *root) {
    self->viewStack[0] = root;
    self->stackIndex = 0;
    root->parent = self;
    root->enter();
}

// basedUIView::push_view (0x020acdd8): leaves the top view, pushes child and enters it
void basedUIView_push_view(basedUIView *self, basedUIView *child) {
    self->viewStack[self->stackIndex]->leave();
    self->viewStack[self->stackIndex]->parent = NULL;
    self->stackIndex++;
    self->viewStack[self->stackIndex] = child;
    child->parent = self;
    child->enter();
}

// basedUIView::pop_view (0x020ace40): leaves the top view, removes it and enters the view below
void basedUIView_pop_view(basedUIView *self) {
    self->viewStack[self->stackIndex]->leave();
    self->viewStack[self->stackIndex]->parent = NULL;
    self->stackIndex--;
    self->viewStack[self->stackIndex]->enter();
}

// basedUIView::serialize (0x020ace9c): writes viewId, parent, stackIndex and the views below the top to the buffer
void basedUIView::serialize(u8 **buf) {
    u32 i;
    u32 parentAddress;
    void *entry;

    MI_CpuCopy(&viewId, *buf, 4);
    *buf += 4;
    parentAddress = (u32)parent;
    MI_CpuCopy(&parentAddress, *buf, 4);
    *buf += 4;
    MI_CpuCopy(&stackIndex, *buf, 1);
    *buf += 1;
    for (i = 0; i < stackIndex; i++) {
        entry = viewStack[i];
        MI_CpuCopy(&entry, *buf, 4);
        *buf += 4;
    }
}

// basedUIView::deserialize (0x020acf5c): reads back what serialize wrote
void basedUIView::deserialize(u8 **buf) {
    u32 i;
    u32 parentAddress;
    void *entry;

    MI_CpuCopy(*buf, &viewId, 4);
    *buf += 4;
    MI_CpuCopy(*buf, &parentAddress, 4);
    *buf += 4;
    parent = (basedUIView *)parentAddress;
    MI_CpuCopy(*buf, &stackIndex, 1);
    *buf += 1;
    for (i = 0; i < stackIndex; i++) {
        MI_CpuCopy(*buf, &entry, 4);
        *buf += 4;
        viewStack[i] = (basedUIView *)entry;
    }
}

// fileSelUIViewCtrl: the controller of the menu screens (UI objects, the two static views, VRAM setup, saving,
// OAM groups) and the subtask functions that drive it.

// fileSelUIViewCtrl::initUIObject (0x020ad020): clears the UI object table and initialises every object
void fileSelUIViewCtrl_initUIObject(fileSelUIViewCtrl *self) {
    u32 i;

    self->uiObjectCount = 0;
    MI_CpuFill8(self->uiObjects, 0, 0x2100);
    for (i = 0; i < 0x60; i++) {
        UIObject_init(&self->uiObjects[i], (u8)i);
    }
}

// Recognize standard non-allocating placement construction in the fixed storage of the static views.
#pragma use_simple_stdpnew on

// Placement form of operator new: returns the given address, to construct a view in static storage.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

extern u8 fileSelViewStorage[]; // storage of the file select view (a local static fileSelUIView in the original)

static inline UIObject *getObject(UIObject *objects, u8 n) {
    return &objects[n];
}
// Sets a file select UI object to its cell animation resource and starts it
static inline void setupCellObject(UIObject *object, u16 cellId, OBJInfo *info) {
    object->cellResourceId = cellId;
    object->scale = 0x1000;
    object->cellPlayer = subTask_GetNewCellAnimation(&object->cellIndex);
    NNS_G2dInitCellAnimation(object->cellPlayer, NNS_G2dGetAnimSequenceByIdx(info->animBank, object->cellResourceId),
                    info->cellBank);
}

// fileSelUIViewCtrl::initialize() (0x020ad070): constructs the two local static views, loads the screen resources and
// the cell animations of the file select screen, and initialises the views
void fileSelUIViewCtrl::vfunc0(void) {
    u32 zero;
    s32 none;
    u32 objIndex;
    // Cell animation of each object after the first three
    u8 cellIds[0x33] = {
        0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25,
        26, 27, 28, 29, 30, 31, 32, 33, 34, 36, 32, 33, 32, 33, 32, 33, 32, 33, 32, 33, 32, 33, 32, 33, 37,
    };
    u32 *dispcnt;
    s32 i;
    s32 j;
    u8 *res;
    u32 k;
    u32 *app;

    if ((subtaskDialog.rootViewGuard & 1) == 0) {
        ::new (&subtaskDialog.rootView) emptyUIView;
        subtaskDialog.rootViewGuard |= 1;
    }
    if ((subtaskDialog.fileViewGuard & 1) == 0) {
        ::new (fileSelViewStorage) fileSelUIView;
        subtaskDialog.fileViewGuard |= 1;
    }
    basedUIView::vfunc0();
    zero = 0;
    objIndex = 0;
    pendingFlag = zero;
    oamBuffer = EL_GetGlobalAdr(0x200, 4);
    bgCharBuffer = EL_GetGlobalAdr(0x8000, 0x20);
    fileSelUIViewCtrl_initUIObject(this);
    MI_CpuFill8(::screenResources.bg, zero, 0x80);
    MI_CpuFill8(slotsA, zero, 0x80);
    MI_CpuFill8(slotsB, zero, 0x80);
    fileSelUIViewCtrl_initVram(this);
    res = (u8 *)&::screenResources;
    screenResources = (ScreenResources *)res;
    initBgWithLoadVram(&screenResources->bg[1].info, 1, 0x12, 0x13, -1, zero);
    initBgCharWithLoadVram(&slotsB[1].info, 1, 0x80000000, 0x2000, zero);
    initBgWithLoadVram(&screenResources->bg[2].info, 2, -1, -1, -1, zero);
    initScrWithLoad(&screenResources->bg[1].info, 1, 0x21);
    initScrWithLoad(&screenResources->bg[2].info, 2, 0x22);
    bg1ScreenBuffer = EL_GetGlobalAdr(((ScreenResources *)res)->bg[1].info.scrChunk->szByte, 4);
    bg2ScreenBuffer = EL_GetGlobalAdr(((ScreenResources *)res)->bg[2].info.scrChunk->szByte, 4);
    initScrWithLoad(&slotsA[1].info, 1, 0x80000005);
    initScrWithLoad(&slotsA[2].info, 2, 0x29);
    dispcnt = (u32 *)0x04001000;
    *dispcnt &= 0xffcfffef;
    initObjWithLoadVram(&screenObjInfo, 0x80000002, -1, 0x1f, 0x1f4);
    initCellAnimation(&screenObjInfo, 0x1d, 0x1e);
    initObjWithLoadVram(&objInfo, 0x17, 0x2000, -1, 0);
    initCellAnimation(&objInfo, 0x1b, 0x1c);
    *dispcnt = (*dispcnt & ~0x1f00) | 0x1900;
    // one pointer to the shared object block serves both calls and the second loop below
    OBJInfo *sharedCells = &screenObjInfo;
    NNS_G2dInitImageProxy((NNSG2dImageProxy *)((u32)sharedCells + 0x28));
    NNS_G2dInitImagePaletteProxy((NNSG2dImagePaletteProxy *)((u32)sharedCells + 0x4c));
    ClearCellDrawn();
    for (i = zero; i < 3; i++) {
        setupCellObject(getObject(uiObjects, objIndex), zero, &objInfo);
        objIndex++;
        uiObjectCount++;
    }
    for (j = zero; j < 0x33; j++) {
        setupCellObject(getObject(uiObjects, objIndex), cellIds[j], sharedCells);
        objIndex++;
        uiObjectCount++;
    }
    for (k = 0; k < 4; k++) {
        uiObjects[(u8)(k + 0x36)].unk_02 = (u8)k + 1;
        uiObjectCount++;
    }
    *(u32 *)(groupSelListPanelFromX + 0x808) = 0x40000;
    Knife_Message_setPendingPtr(0xde);
    app = (u32 *)KnifeApp_getInstance();
    app[4] = 0;
    app[5] = 0;
    rootView = &subtaskDialog.rootView;
    fileView = (basedUIView *)(fileSelUIView *)fileSelViewStorage;
    if (screenFlags.lobbyResult == 0 ||
        ((s8)screenFlags.lobbyNextScreen != 3 && (s8)screenFlags.lobbyNextScreen != 2 &&
         (s8)screenFlags.lobbyNextScreen != 4)) {
        rootView->vfunc0();
        fileView->vfunc0();
    }
    basedUIView_setRootView(this, fileView);
    unk_430 = (u8 *)&stackIndex + 1;
    itemget_shownMessageBits = 0;
}

#pragma use_simple_stdpnew reset

// Read-modify-write of a sub screen BG control register. The old value goes through a local, which the matched code
// needs: with a single expression the address of screenFlags is materialised one statement later.
static inline void setBgControl(volatile u16 *reg, int bits) {
    u16 old = *reg;
    *reg = (old & 0x43) | bits; // keeps the priority and mosaic bits
}

static inline void setBgPriority(volatile u16 *reg, int priority) {
    u16 old = *reg;
    *reg = (old & ~3) | priority;
}

// fileSelUIViewCtrl::initVram (0x020ad528): sets up the graphics mode, the four sub-screen BG controls, clears their
// screen data and sets the blend values in the screen flags block
void fileSelUIViewCtrl_initVram(fileSelUIViewCtrl *self) {
    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    setBgControl((volatile u16 *)0x0400100e, 0x1090);
    setBgControl((volatile u16 *)0x0400100c, 0x5100);
    setBgControl((volatile u16 *)0x0400100a, 0x5300);
    setBgControl((volatile u16 *)0x04001008, 0x150c);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG1ScrPtr() + 0x600, 0x200);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG1ScrPtr() + 0x800, 0x800);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG2ScrPtr() + 0x600, 0x200);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    setBgPriority((volatile u16 *)0x04001008, 0);
    setBgPriority((volatile u16 *)0x0400100a, 1);
    setBgPriority((volatile u16 *)0x0400100c, 2);
    setBgPriority((volatile u16 *)0x0400100e, 3);
    *(u32 *)((u8 *)&screenFlags + 0xfc) = 4;
    *(u32 *)((u8 *)&screenFlags + 0x100) = 8;
    *(u32 *)((u8 *)&screenFlags + 0x104) = 0xa;
    *(u32 *)((u8 *)&screenFlags + 0x108) = 6;
}

// fileSelUIViewCtrl::serialize (0x020ad668): writes the base view, then the two flag bytes
void fileSelUIViewCtrl::serialize(u8 **buf) {
    basedUIView::serialize(buf);
    MI_CpuCopy(&uiObjectCount, *buf, 1);
    *buf += 1;
    MI_CpuCopy(&selectedSlot, *buf, 1);
    *buf += 1;
}

// fileSelUIViewCtrl::deserialize (0x020ad6bc): reads back what serialize wrote
void fileSelUIViewCtrl::deserialize(u8 **buf) {
    basedUIView::deserialize(buf);
    MI_CpuCopy(*buf, &uiObjectCount, 1);
    *buf += 1;
    MI_CpuCopy(*buf, &selectedSlot, 1);
    *buf += 1;
}

// Frees a buffer pointer if it is set, then clears the pointer
#define FILESEL_FREE(ptr)   \
    if ((ptr) != NULL) {    \
        GlobalFree(ptr);    \
        (ptr) = NULL;       \
    }

// Frees the four buffers of a slot
#define FILESEL_FREE_SLOT(slot)            \
    FILESEL_FREE((slot)->info.palBuf);     \
    FILESEL_FREE((slot)->info.charBuf);    \
    FILESEL_FREE((slot)->info.scrBuf);     \
    FILESEL_FREE((slot)->langCharBuf);

// fileSelUIViewCtrl::finalize (0x020ad710): releases the objects and buffers of the screen
void fileSelUIViewCtrl::vfunc2(void) {
    u32 i;
    void *oam;
    ScreenResources *obj;
    ScreenBgSlot *slot;

    oam = oamBuffer;
    obj = screenResources;
    if (oam != NULL) {
        GlobalFree(oam);
        oamBuffer = NULL;
    }
    subTask_free_objinfo(&obj->objInfo);
    subTask_free_objinfo(&objInfo);
    FILESEL_FREE(bg1ScreenBuffer);
    FILESEL_FREE(bg2ScreenBuffer);
    FILESEL_FREE(bgCharBuffer);
    for (i = 0; i < 4; i++) {
        subTask_free_slot(i);
        slot = &slotsA[i];
        FILESEL_FREE_SLOT(slot);
        slot = &slotsB[i];
        FILESEL_FREE_SLOT(slot);
    }
    ClearCellDrawn();
}

static inline UIObject *GetObj(fileSelUIViewCtrl *self, u8 index) {
    return &self->uiObjects[index];
}

// fileSelUIViewCtrl::update (0x020ad87c): runs the view's update, copies the positions of four entries and updates
// the entries
#pragma opt_common_subs off
void fileSelUIViewCtrl::vfunc1(void) {
    u32 i;

    fileSelUIViewCtrl_clearOamCount(this);
    if (pendingFlag != 0) {
        ChangeSubTask(pendingFlag & 0x7f);
        pendingFlag = 0;
        return;
    }
    viewStack[stackIndex]->vfunc1();
    for (i = 0; i < 4; i++) {
        UIObject *o = GetObj(this, i + 0x36);
        *(s32 *)(((u8 *)&::screenResources) + i * 8 + 0x3000 + 0xd8) = o->pos.x >> 12;
        *(s32 *)(((u8 *)&::screenResources) + i * 8 + 0x3000 + 0xdc) = o->pos.y >> 12;
    }
    for (i = 0; i < uiObjectCount; i++) {
        UIObject_update(&uiObjects[i]);
    }
}
#pragma opt_common_subs reset

// fileSelUIViewCtrl_clearOamCount (0x020ad954): no debug name; sets the OAM counter to zero
void fileSelUIViewCtrl_clearOamCount(fileSelUIViewCtrl *self) {
    self->oamCount = 0;
}

// fileSelUIViewCtrl::addOamEntry(unsigned char) (0x020ad964): adds the OAM entries of one list entry
void fileSelUIViewCtrl_addOamEntry_0ad964(fileSelUIViewCtrl *self, u8 index) {
    self->oamCount += (u16)addOamUiObj((GXOamAttr *)self->oamBuffer, 0x40, &self->uiObjects[index]);
}

// fileSelUIViewCtrl_addOamEntry_0ad9a4 (0x020ad9a4): pushes a group of count OAM entries of the same size when their
// bounding box touches the screen
void fileSelUIViewCtrl_addOamEntry_0ad9a4(fileSelUIViewCtrl *self, const void *entries, s32 count) {
    const UiOamWord *obj = (const UiOamWord *)entries;
    UiOamSize table[12] = {{8, 8},   {16, 16}, {32, 32}, {64, 64}, {16, 8},  {32, 8},
                           {32, 16}, {64, 32}, {8, 16},  {8, 32},  {16, 32}, {32, 64}};
    u32 index = obj->shape * 4 + obj->size;
    const UiOamSize *sizes = table;
    u32 left = obj->x;
    u32 top = obj->y;
    u32 right = table[index].w + left;
    u32 bottom = sizes[index].h + top;
    s32 i;

    for (i = 1; i < count; i++) {
        if (left > obj[i].x) {
            left = obj[i].x;
        }
        if (right > obj[i].x + table[index].w) {
            right = obj[i].x + table[index].w;
        }
        if (top > obj[i].y) {
            top = obj[i].y;
        }
        if (bottom < obj[i].y + table[index].h) {
            bottom = obj[i].y + table[index].h;
        }
    }
    if ((s32)right < 0) {
        return;
    }
    if ((s32)left >= 0x100 || (s32)top >= 0xc0) {
        return;
    }
    if ((s32)bottom < 0 || count <= 0) {
        return;
    }
    OamRing_Push((OamRing *)self->screenResources, (const OamRecord *)entries, (u16)count);
}

// Sets up the file select view controller.
void subTask_fileSel_init(void) {
    fileSelCtrl.fileSelUIViewCtrl::vfunc0();
}

// Releases the file select view controller.
void subTask_fileSel_end(void) {
    fileSelCtrl.fileSelUIViewCtrl::vfunc2();
}

// Per frame update of the file select sub task.
void subTask_fileSel(void) {
    fileSelCtrl.fileSelUIViewCtrl::vfunc1();
}

// fileSelUIViewCtrl slot 4 (0x020adafc): empty
void fileSelUIViewCtrl::leave(void) {
}

// fileSelUIViewCtrl slot 3 (0x020adb00): empty
void fileSelUIViewCtrl::enter(void) {
}
