#pragma define_section init ".init" RX
#pragma section init begin
#include "types.h"
extern u8 data_0211b040[], data_0211b028[], data_0211affc[], data_0211afe8[], data_0211b010[];
extern void *data_021770a8[];
extern "C" void __sinit_020df398(void) {
    data_021770a8[2] = data_0211b040;
    data_021770a8[0] = data_0211b028;
    data_021770a8[1] = data_0211affc;
    data_021770a8[3] = data_0211afe8;
    data_021770a8[4] = data_0211b010;
}
#pragma section init end
