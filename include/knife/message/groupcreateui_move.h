#ifndef KNIFE_MESSAGE_GROUPCREATEUI_MOVE_H
#define KNIFE_MESSAGE_GROUPCREATEUI_MOVE_H

// groupCreateUIView move functions (0x020ab6d0 to 0x020aba60, src/wip/E/groupcreateui_move.cpp). Same shape as the
// playStyleSelUIView moves (playstyleselui_move.h): durationFP and the start position of four UIObjects of the
// file select controller block (uiObjects[26] to [29], data_0217f41c, data_0217f474, data_0217f4cc, data_0217f524)
// and the shared list object fileSelListPanel (uiObjects[23]).

#include "engine/functions.h"
#include "ui/fileselui.h"
#include "ui/groupcreateui.h"
#include "ui/view_motion.h"
#include "ui/widget/uiobject.h"

extern UIObject data_0217f41c;
extern UIObject data_0217f474;
extern UIObject data_0217f4cc;
extern UIObject data_0217f524;
extern const UIPos2 data_020de89c[]; // group create slide positions: (x, y) of two objects (unsized: the load order of the move functions depends on it)



#endif
