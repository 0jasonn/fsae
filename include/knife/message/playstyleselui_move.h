#ifndef KNIFE_MESSAGE_PLAYSTYLESELUI_MOVE_H
#define KNIFE_MESSAGE_PLAYSTYLESELUI_MOVE_H

// playStyleSelUIView move functions (0x020aad08 to 0x020ab098, src/wip/E/playstyleselui_move.cpp). Each one sets the
// durationFP and start position of the five UIObjects of the play style list (playStyleSel_row0Object0, playStyleSel_row0Object1,
// playStyleSel_row1Object0, playStyleSel_row1Object1 and fileSelListPanel, stride 0x58 inside the file select controller block fileSelCtrl)
// and starts their move with UIObject_movePos.

#include "ui/playstyleselui.h"
#include "ui/view_motion.h"
#include "ui/fileselui.h"
#include "ui/widget/uiobject.h"

extern UIObject playStyleSel_row0Object0;
extern UIObject playStyleSel_row0Object1;
extern UIObject playStyleSel_row1Object0;
extern UIObject playStyleSel_row1Object1;

extern const UIPos2 playStyleSel_slidePositionTable[]; // play style slide positions: (x, y) of two objects (unsized: the load order of the move functions depends on it)



#endif
