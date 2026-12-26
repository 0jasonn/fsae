#ifndef UI_WIDGET_BASEDUIVIEW_H
#define UI_WIDGET_BASEDUIVIEW_H

// basedUIView: a screen of the touch UI. Each view is a C++ object with a vtable (slot 3 = enter, slot 4 = leave)
// and keeps a stack of child views in the view that owns them.

#include "types.h"

class basedUIView;

// UIView: the part that all views share (slots and members). basedUIView and the views that hold a list of their own
// derive from it; its own vtable is never stored in the ROM.
class UIView {
public:
    virtual void vfunc0(void); // vtable slots 0 to 2 are not used by the functions in baseduiview.cpp
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void); // vtable slot 3
    virtual void leave(void); // vtable slot 4
    virtual void serialize(u8 **buf); // vtable slot 5
    virtual void deserialize(u8 **buf); // vtable slot 6

    /* 04 */ u32 viewId; // set to 7 by basedUIView_initialize, serialized
    /* 08 */ basedUIView *parent;
    /* 0c */ basedUIView *viewStack[8];
    /* 2c */ s8 stackIndex; // index of the top view in viewStack
};

class basedUIView : public UIView {
public:
    virtual void vfunc0(void);
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
    virtual void serialize(u8 **buf);
    virtual void deserialize(u8 **buf);
};

extern "C" {
void basedUIView_initialize(basedUIView *self);
void basedUIView_setRootView(basedUIView *self, basedUIView *root);
void basedUIView_push_view(basedUIView *self, basedUIView *child);
void basedUIView_pop_view(basedUIView *self);
void basedUIView_serialize(basedUIView *self, u8 **buf);
void basedUIView_deserialize(basedUIView *self, u8 **buf);
void groupCreateUIView_vfunc2(void *self);
}

#endif
