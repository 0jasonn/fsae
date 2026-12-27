#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/subtask_hex_api.h"
#include "engine/screen_globals.h"

extern "C" void subtask_hex_ascii_work(int a, int b, unsigned long c);
// Calls hex_ascii_chg0 with the text buffer of the work block (offset 0x938).
void subtask_hex_ascii_work(int a, int b, unsigned long c) {
    u8 *work = (u8 *)screenFlags.work;

    hex_ascii_chg0(a, b, c, work + 0x938);
}
