#ifndef UI_MODESELUI_VIEW_H
#define UI_MODESELUI_VIEW_H

// modeSelUIView: the mode select screen of a save file (start, copy and remove).

#include "types.h"
#include "ui/widget/baseduiview.h"

class modeSelUIView : public basedUIView {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update
    virtual void vfunc2(void);
    virtual void enter(void); // viewWillApper
    virtual void leave(void);

    /* 30 */ s32 savedPosYCount; // cleared at the end of initialize
    /* 34 */ s32 savedPosY[8]; // y positions of the two title objects, pushed by the copy screen
    /* 54 */ basedUIView *child; // the playStyleSelUIView object (modeSelPlayStyleView)
    /* 58 */ u8 fileSlots[2]; // copy screen: save slot of each listed target
    /* 5a */ u8 fileCount; // copy screen: number of listed targets
    /* 5b */ s8 cursor; // cursor on yes / no
    /* 5c */ u8 state;
    /* 5d */ u8 step;
    /* 5e */ u8 timer;
    /* 5f */ u8 needsRedraw;
    /* 60 */ u16 pendingMessageId;
};

extern "C" {
void modeSelUIView_move(modeSelUIView *self, s32 step);
void modeSelUIView_moveIn(void *self);
void modeSelUIView_moveOut(void *self);
s32 modeSelUIView_updateApper(void *self);
s32 modeSelUIView_updateMain(void *self);
s32 modeSelUIView_updateDisapper(void *self);
s32 modeSelUIView_updateCopy(void *self);
s32 modeSelUIView_updateRemove(void *self);
void modeSelUIView_updateCopyFileselScreen(modeSelUIView *self);
void modeSelUIView_setupTextRender(modeSelUIView *self);
}

#endif
