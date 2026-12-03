#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
struct PaneClassInfo { const PaneClassInfo *parent; };
extern PaneClassInfo data_02126a60, data_02126a98, data_02126ad4, data_02126b1c;
extern "C" void __sinit_020df524(void) { data_02126a98.parent = &data_02126a60; }
extern "C" void __sinit_020df53c(void) { data_02126ad4.parent = &data_02126a60; }
extern "C" void __sinit_020df554(void) { data_02126b1c.parent = &data_02126a60; }
#pragma section init end
