#ifndef UI_MODESELUI_VIEW_H
#define UI_MODESELUI_VIEW_H

// modeSelUIView: the mode select screen (new / copy / remove). Only the fields the matched functions use are named.
// The view derives from basedUIView (vtable at data_02124af8 is the playStyleSelUIView one; the modeSel vtable is at
// data_02124b64). Slot 0 of the vtable is initialize, slot 1 update, slot 2 an empty function, slot 3 viewWillApper,
// slot 4 leave.

#include "types.h"
#include "ui/fileselui.h"
#include "ui/widget/baseduiview.h"
#include "ui/view_construction.h"

typedef struct ModeSelUIView {
    /* 00 */ basedUIView base;
    /* 30 */ s32 savedPosYCount; // cleared at the end of initialize
    /* 34 */ s32 savedPosY[8]; // y positions of the two title objects, pushed by the copy screen (count at 0x30) and restored when it ends
    /* 54 */ basedUIView *child; // the playStyleSelUIView object (modeSelPlayStyleView)
    /* 58 */ u8 fileSlots[2]; // copy screen: save slot of each listed target
    /* 5a */ u8 fileCount; // copy screen: number of listed targets
    /* 5b */ s8 cursor; // cursor on yes / no
    /* 5c */ u8 state;
    /* 5d */ u8 step;
    /* 5e */ u8 timer;
    /* 5f */ u8 needsRedraw;
    /* 60 */ u16 pendingMessageId;
} ModeSelUIView;

extern "C" {
void modeSelUIView_initialize(ModeSelUIView *self);
void modeSelUIView_viewWillApper(ModeSelUIView *self);
void modeSelUIView_leave(ModeSelUIView *self);
void modeSelUIView_update(ModeSelUIView *self);
void modeSelUIView_move(ModeSelUIView *self, s32 step);
s32 modeSelUIView_updateApper(void *self);
s32 modeSelUIView_updateMain(void *self);
s32 modeSelUIView_updateDisapper(void *self);
s32 modeSelUIView_updateCopy(void *self);
s32 modeSelUIView_updateRemove(void *self);
void modeSelUIView_moveIn(void *self);
#include "engine/screen_globals.h"
extern u8 data_02124af8[];
}

#endif
