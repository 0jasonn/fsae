// Static initializers of the class information of the layout panes: Picture, Window and TextBox have Pane as parent.

#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
struct PaneClassInfo { const PaneClassInfo *parent; };
extern PaneClassInfo paneClassInfo, pictureClassInfo, windowClassInfo, textBoxClassInfo;
// Static initializer of the class info of Pane, the root pane class: it has no parent.
extern "C" void EXT_TestResetCounter(void) { paneClassInfo.parent = 0; }
extern "C" void __sinit_020df524(void) { pictureClassInfo.parent = &paneClassInfo; }
extern "C" void __sinit_020df53c(void) { windowClassInfo.parent = &paneClassInfo; }
extern "C" void __sinit_020df554(void) { textBoxClassInfo.parent = &paneClassInfo; }
#pragma section init end
