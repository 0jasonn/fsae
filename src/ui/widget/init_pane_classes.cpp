#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
struct PaneClassInfo { const PaneClassInfo *parent; };
extern PaneClassInfo data_02126a60, data_02126a98, data_02126ad4, data_02126b1c;
// Static initializer of the root Pane class info (0x020df510, dsd name EXT_TestResetCounter): its parent is none.
extern "C" void EXT_TestResetCounter(void) { data_02126a60.parent = 0; }
extern "C" void __sinit_020df524(void) { data_02126a98.parent = &data_02126a60; }
extern "C" void __sinit_020df53c(void) { data_02126ad4.parent = &data_02126a60; }
extern "C" void __sinit_020df554(void) { data_02126b1c.parent = &data_02126a60; }
#pragma section init end
