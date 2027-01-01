#ifndef UI_GROUPCREATEUI_H
#define UI_GROUPCREATEUI_H

// groupCreateUIView: the group create screen (host a wireless group or look for one).

#include "types.h"
#include "ui/widget/baseduiview.h"
#include "ui/widget/uiobject.h"

class groupCreateUIView : public basedUIView {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update
    virtual void vfunc2(void);
    virtual void enter(void); // viewWillApper
    virtual void leave(void);

    /* 30 */ basedUIView *rootView;
    /* 34 */ basedUIView *secondView; // the groupSelectUIView object (groupCreateGroupSelView)
    /* 38 */ s32 entryCount; // number of saved states in entries
    /* 3c */ s32 entries[8];
    /* 5c */ s16 timer; // wait timer of the error dialog
    /* 5e */ s8 cursor;
    /* 5f */ u8 state;
    /* 60 */ u8 hasConnectError;
};

// The two rows of the screen in the objects of the controller (uiObjects[26] to [29]), highlighted and normal
extern UIObject groupCreate_row0Object0;
extern UIObject groupCreate_row0Object1;
extern UIObject groupCreate_row1Object0;
extern UIObject groupCreate_row1Object1;

extern "C" {
void groupCreateUIView_move_in(groupCreateUIView *self);
void groupCreateUIView_move_in_return(groupCreateUIView *self);
void groupCreateUIView_move_out_return(groupCreateUIView *self);
void groupCreateUIView_move_out(groupCreateUIView *self);
}

#endif
