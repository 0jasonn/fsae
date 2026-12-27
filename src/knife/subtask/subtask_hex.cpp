#include "engine/functions.h"
#include "engine/str_format.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask_hex_api.h"

extern "C" void *FindByteForward(void *buf, u8 value, u32 size);

// Formats c into the 16 byte buffer d by mode a: decimal padded to width b with zeros (0) or spaces (1), plain decimal
// (2), hex padded to width b with zeros (4) or spaces (5), plain hex (6). Returns the length.
int hex_ascii_chg0(int a, int b, unsigned long c, void *d) {
    char fmtWide[5] = "%02d";
    char fmtNarrow[4] = "%2d";
    int len;

    MI_CpuFill8(d, 0, 0x10);
    switch (a) {
    case 0:
        fmtWide[2] = b + '0';
        Str_Sprintf((u8 *)d, (const u8 *)fmtWide, c);
        break;
    case 1:
        fmtNarrow[1] = b + '0';
        Str_Sprintf((u8 *)d, (const u8 *)fmtNarrow, c);
        break;
    case 2:
        Str_Sprintf((u8 *)d, (const u8 *)"%d", c);
        break;
    case 4:
        fmtWide[2] = b + '0';
        fmtWide[3] = 'x';
        Str_Sprintf((u8 *)d, (const u8 *)fmtWide, c);
        break;
    case 5:
        fmtNarrow[1] = b + '0';
        fmtNarrow[2] = 'x';
        Str_Sprintf((u8 *)d, (const u8 *)fmtNarrow, c);
        break;
    case 6:
        Str_Sprintf((u8 *)d, (const u8 *)"%x", c);
        break;
    }
    len = (u8 *)FindByteForward(d, 0, 0x10) - (u8 *)d;
    return len;
}
