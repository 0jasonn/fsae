#include "engine/functions.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_visitor.h"

// Provisional name. Visit the pane before recursively visiting its children.
void Pane_visitTree(void *obj, void *arg) {
    Pane *self = (Pane *)obj;
    s32 i;

    ((PaneVisitor *)self)->visit(arg);
    for (i = 0; i < self->childCount; i++) {
        Pane_visitTree(self->children[i], arg);
    }
}
