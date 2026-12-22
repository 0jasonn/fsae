#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Functions in this file (provisional name for a func_ address):
//   subTask_staffroll_setFlagOff (0x020ae280): subTask_staffroll_setFlagOff, sets the flag byte to 0xff
//   subTask_staffroll_cutout (0x020ae294)

// The first two bytes of the staff roll state: the started flag and the finale flag. The size is part of the
// declaration: with an unsized array mwccarm stores the byte after computing the scroll offset.
extern u8 data_02180da8[2];
extern u8 data_0217d23c[]; // +0xf8 is the scroll offset

// subTask_staffroll_setFlagOff (0x020ae280): sets the flag byte of the screen state to 0xff
void subTask_staffroll_setFlagOff(void) {
    ((s8 *)data_02180da8)[1] = -1;
}

#pragma opt_propagation off
// subTask_staffroll_cutout (0x020ae294): clears the finale flag and sets the scroll offset to -16
void subTask_staffroll_cutout(void) {
    s32 zero;

    zero = 0;
    data_02180da8[1] = zero;
    *(s32 *)(data_0217d23c + 0xf8) = zero - 0x10;
}
#pragma opt_propagation reset
