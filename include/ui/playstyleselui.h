#ifndef UI_PLAYSTYLESELUI_H
#define UI_PLAYSTYLESELUI_H

// playStyleSelUIView: the play style select screen (single player or wireless).

#include "types.h"
#include "ui/widget/baseduiview.h"
#include "ui/widget/uiobject.h"
#include "sdk/os/os_boot.h"

class playStyleSelUIView : public basedUIView {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update
    virtual void vfunc2(void);
    virtual void enter(void); // viewWillApper
    virtual void leave(void);

    /* 30 */ basedUIView *rootView;
    /* 34 */ basedUIView *secondView; // the groupCreateUIView object (playStyleGroupCreateView)
    /* 38 */ s32 entryCount; // number of saved cursors in entries
    /* 3c */ u32 entries[8];
    /* 5c */ u8 timer;
    /* 5d */ s8 cursor;
    /* 5e */ u8 state;
};

// The two rows of the screen in the objects of the controller (uiObjects[19] to [22]), highlighted and normal
extern UIObject playStyleSel_row0Object0;
extern UIObject playStyleSel_row0Object1;
extern UIObject playStyleSel_row1Object0;
extern UIObject playStyleSel_row1Object1;

extern "C" {
void playStyleSelUIView_move_in(playStyleSelUIView *self);
void playStyleSelUIView_move_out(playStyleSelUIView *self);
void playStyleSelUIView_move_in_return(playStyleSelUIView *self);
void playStyleSelUIView_move_out_return(playStyleSelUIView *self);
void playStyleSelUIView_clearScreen(playStyleSelUIView *self);
}

#endif
