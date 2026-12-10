// ROUND 21 (T4): matched by reusing the parameter 'length' as the result variable (ROM keeps result in r2 = the length register).
// ROUND 20 (T4): 8 diff lines (compiles with FSi_SendCommand; the r19 copy listed in open_r20.txt was the wrong file). ROM: result in r2, `sub r2,r4,#2` (-1 from the hoisted constant 1) executed before the cmp, then `ldrhi r2,[sp,#4]` overrides it, single exit `mov r0,r2`; mwcc emits subls/ldrhi into r0 and returns early. Tried -1-first, nested else, || / && forms (8-16). [measured 8 diff lines]
// ROUND 19 (T4): 6 diff lines at best (form B/D). ROM keeps result in r2 so the exit is a single "mov r0,r2" with ldrne r2 / ldrhi r2 conditional loads; mwcc always early-returns the then arm or keeps result in r0. Tried ~40 forms: if/else, ternaries, B/C/D/E/F/G shapes, s32/u32/int types for struct field and result, bf.py pragmas. The callee is FSi_SendCommand (now matched, ok/fs_send_command.cpp).
// 4 diff lines: ROM keeps result in r2 (ldrne r2/mov r0,r2, r4=1 for -1 via sub r4,#2); mine early-returns or reorders. Tried if/else forms, ternary.
#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"

s32 FS_ReadFile(FSFile *file, void *buffer, s32 length) {
    struct {
        void *buffer;
        s32 length;
    } args;

    file->argument = &args;
    args.buffer = buffer;
    args.length = length;
    if (FSi_SendCommand(file, 0, 1) != 0) {
        length = args.length;
    } else {
        length = -1;
        if ((u32)(file->error - 5) > 1) {
            length = args.length;
        }
    }
    return length;
}
