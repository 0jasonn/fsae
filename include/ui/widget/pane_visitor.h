#ifndef UI_WIDGET_PANE_VISITOR_H
#define UI_WIDGET_PANE_VISITOR_H

// Virtual interface of a pane, for the functions that walk the tree. Unnamed namespace: no vtable is emitted for it.
namespace {
class PaneVisitor {
public:
    virtual void *classInfo(void);
    virtual void release(void *arg);
    virtual void setOffset(void *ctx, void *delta);
    virtual void visit(void *arg);
};
}

#endif
