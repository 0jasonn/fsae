#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
struct PaneClassInfo { const PaneClassInfo *parent; };
extern PaneClassInfo paneClassInfo, pictureClassInfo, windowClassInfo, textBoxClassInfo;
// Static initializer of the root Pane class info (0x020df510, dsd name EXT_TestResetCounter): its parent is none.
extern "C" void EXT_TestResetCounter(void) { paneClassInfo.parent = 0; }
extern "C" void __sinit_020df524(void) { pictureClassInfo.parent = &paneClassInfo; }
extern "C" void __sinit_020df53c(void) { windowClassInfo.parent = &paneClassInfo; }
extern "C" void __sinit_020df554(void) { textBoxClassInfo.parent = &paneClassInfo; }
#pragma section init end
