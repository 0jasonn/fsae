#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_command.h"

// Default command handlers, by command; they run when the archive has no hook for it
static const FSCommandFunc sDefaultCommands[] = {
    FSi_ReadFileDefault, FSi_WriteFileDefault,
    FSi_SeekDirDefault, FSi_ReadDirDefault,
    FSi_FindPathDefault, FSi_GetPathDefault,
    FSi_OpenFileFastDefault, FSi_OpenFileDirectDefault,
    Stub_ReturnZeroB, Stub_ReturnZeroB,
    Stub_ReturnZeroB, Stub_ReturnZeroB,
    Stub_ReturnZeroB,
};

// FSi_TranslateCommand: runs command on file through the archive hook when the archive handles it, else through the
// default handler table; 0x101 from the hook means "not handled".
s32 FSi_TranslateCommand(FSFile *file, u32 command, s32 blocking) {
    FSArchiveContext *context;
    s32 result;
    s32 ret;

    context = file->arc->context;
    result = 0x101;
    if ((context->procFlags & (1 << command)) != 0) {
        result = context->proc(file, command);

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
            result = sDefaultCommands[command](file);
        }
    }
    ret = result;
    if (blocking != 0) {
        ret = FSi_WaitForArchiveCompletion(file, result);
    }
    return ret;
}
