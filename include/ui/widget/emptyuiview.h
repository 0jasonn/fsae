#ifndef UI_WIDGET_EMPTYUIVIEW_H
#define UI_WIDGET_EMPTYUIVIEW_H

#include "ui/widget/baseduiview.h"

// A view that shows nothing: the root of a view stack
class emptyUIView : public basedUIView {
public:
    virtual void vfunc1(void) {}
    virtual void vfunc2(void) {}
    virtual void enter(void) {}
    virtual void leave(void) {}
};

#endif
