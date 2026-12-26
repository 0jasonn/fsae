#ifndef KNIFE_MESSAGE_GROUPCREATEUI_MOVE_H
#define KNIFE_MESSAGE_GROUPCREATEUI_MOVE_H

// groupCreateUIView move functions (0x020ab6d0 to 0x020aba60, src/wip/E/groupcreateui_move.cpp). Same shape as the
// playStyleSelUIView moves (playstyleselui_move.h): durationFP and the start position of four UIObjects of the
// file select controller block (uiObjects[26] to [29], groupCreate_row0Object0, groupCreate_row0Object1, groupCreate_row1Object0, groupCreate_row1Object1)
// and the shared list object fileSelListPanel (uiObjects[23]).

#include "engine/functions.h"
#include "ui/fileselui.h"
#include "ui/groupcreateui.h"
#include "ui/view_motion.h"
#include "ui/widget/uiobject.h"

extern UIObject groupCreate_row0Object0;
extern UIObject groupCreate_row0Object1;
extern UIObject groupCreate_row1Object0;
extern UIObject groupCreate_row1Object1;
extern const UIPos2 groupCreate_slidePositionTable[]; // group create slide positions: (x, y) of two objects (unsized: the load order of the move functions depends on it)



#endif
