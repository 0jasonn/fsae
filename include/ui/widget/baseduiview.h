#ifndef UI_WIDGET_BASEDUIVIEW_H
#define UI_WIDGET_BASEDUIVIEW_H

// The screens of the touch UI. Each view is a C++ object and keeps a stack of child views; only the top one is shown.
// UIView is the interface with the members, basedUIView the base class of all views.

#include "types.h"

class basedUIView;

class UIView {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update, every frame
    virtual void vfunc2(void); // finalize
    virtual void enter(void);  // viewWillApper: the view becomes the top of the stack
    virtual void leave(void);  // viewDidDisapper: the view is covered or removed
    virtual void serialize(u8 **buf);   // writes the state and advances the pointer
    virtual void deserialize(u8 **buf); // reads the state back and advances the pointer

    /* 04 */ u32 viewId; // set to 7 by basedUIView::vfunc0, serialized
    /* 08 */ basedUIView *parent;
    /* 0c */ basedUIView *viewStack[8];
    /* 2c */ s8 stackIndex; // index of the top view in viewStack
};

// What every view does is defined here (ui/fileselui.cpp); vfunc1 to leave come from the view itself.
class basedUIView : public UIView {
public:
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
    virtual void vfunc0(void);
    virtual void serialize(u8 **buf);
    virtual void deserialize(u8 **buf);
};

extern "C" {
void basedUIView_setRootView(basedUIView *self, basedUIView *root);
void basedUIView_push_view(basedUIView *self, basedUIView *child);
void basedUIView_pop_view(basedUIView *self);
}

#endif
