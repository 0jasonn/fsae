#include "global.h"
#include "types.h"
#include "sdk/fs/fs_rom.h"

// Runs the close command and marks the handle as closed.
s32 FSi_ROMFAT_CloseFile(FSArchive *arc, FSFile *file) {
    s32 result = FSi_TranslateCommand(file, 8, 1);

    file->prop = NULL;
    file->stat &= ~0x30;
    return result;
}

// Passes the activate event (command 9) to the archive hook or default handler.
s32 FSi_ROMFAT_Activate(FSArchive *arc) {
    FSFile file;

    FS_InitFile(&file);
    file.arc = arc;
    return FSi_TranslateCommand(&file, 9, 0);
}

// Passes the idle event (command 10) to the archive hook or default handler.
s32 FSi_ROMFAT_Idle(FSArchive *arc) {
    FSFile file;

    FS_InitFile(&file);
    file.arc = arc;
    return FSi_TranslateCommand(&file, 10, 0);
}

// Passes command 11 (suspend) to the archive hook or default handler.
s32 FSi_ROMFAT_Suspend(FSArchive *arc) {
    FSFile file;

    FS_InitFile(&file);
    file.arc = arc;
    return FSi_TranslateCommand(&file, 11, 0);
}

// Passes command 12 (resume) to the archive hook or default handler.
s32 FSi_ROMFAT_Resume(FSArchive *arc) {
    FSFile file;

    FS_InitFile(&file);
    file.arc = arc;
    return FSi_TranslateCommand(&file, 12, 0);
}
