// ROUND 21 (T4): MATCHED. The archive hook takes (file, command): r1 stays live up to the blx, which is why `result` lands in r2. FSArchiveContext.proc is declared
// `s32 (*)(struct FSFile *)` in sdk/fs/fs_archive.h; the call below casts it. Reviewer: retype the field to `s32 (*proc)(struct FSFile *file, u32 command)` and the
// cast in src/sdk/fs/fs_archive_proc.c (`(s32 (*)(struct FSFile *, u32))proc`), then drop the cast here.
#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_command.h"


s32 FSi_TranslateCommand(FSFile *file, u32 command, s32 blocking) {
    FSArchiveContext *context;
    s32 result;
    s32 ret;

    context = file->arc->context;
    result = 0x101;
    if ((context->procFlags & (1 << command)) != 0) {
        result = ((s32 (*)(FSFile *, u32))context->proc)(file, command);

        switch (result) {
        case 0x102:
            context->procFlags &= ~(1 << command);
            result = 0x101;
            break;
        case 0:
        case 1:
        case 4:
        case 256:
            break;
        }
    }
    if (result == 0x101) {
        if (command >= 0xd) {
            result = 4;
        } else {
            result = data_020c90c8[command](file);
        }
    }
    ret = result;
    if (blocking != 0) {
        ret = FSi_WaitForArchiveCompletion(file, result);
    }
    return ret;
}
