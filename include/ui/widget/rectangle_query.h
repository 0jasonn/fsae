#ifndef UI_WIDGET_RECTANGLE_QUERY_H
#define UI_WIDGET_RECTANGLE_QUERY_H
#include "ui/widget/pane.h"
// Four extents in the order consumed by Window's rendering callbacks.
struct WindowExtents { s16 left, right, top, bottom; };
extern "C" WindowExtents func_020b6430(Pane *self, u8 count, PaneItem *parts);
#endif

