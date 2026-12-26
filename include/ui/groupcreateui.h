#ifndef UI_GROUPCREATEUI_H
#define UI_GROUPCREATEUI_H

// groupCreateUIView: the group create screen. Derives from basedUIView (0x00..0x30). Slot 0 of its vtable is
// initialize's first object, slot 3 enter and slot 4 leave are set by initialize through the static block at
// groupCreateGroupSelView. entryCount is the number of saved states in entries[] (0x3c..0x5c).

#include "types.h"
#include "ui/widget/baseduiview.h"

typedef struct GroupCreateUIView {
    /* 00 */ basedUIView base;
    /* 30 */ basedUIView *rootView; // data_0217e2f4 object, set as the root view by initialize
    /* 34 */ basedUIView *secondView; // groupCreateGroupSelView object
    /* 38 */ s32 entryCount;
    /* 3c */ s32 entries[8];
    /* 5c */ s16 timer;
    /* 5e */ s8 cursor;
    /* 5f */ u8 state;
    /* 60 */ u8 hasConnectError;
} GroupCreateUIView;

extern "C" {
void groupCreateUIView_initialize(GroupCreateUIView *self);
void groupCreateUIView_viewWillApper(GroupCreateUIView *self);
void groupCreateUIView_leave(void *self);
void groupCreateUIView_move_in(GroupCreateUIView *self);
void groupCreateUIView_move_in_return(GroupCreateUIView *self);
void groupCreateUIView_move_out_return(GroupCreateUIView *self);
void groupCreateUIView_move_out(GroupCreateUIView *self);
}

#endif
