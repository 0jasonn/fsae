#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_rom.h"

// Default OpenFileFast command: reads the FAT entry of the file id and opens that range; returns 11 for a bad id.
s32 FSi_OpenFileFastDefault(FSFile *file) {
    u32 id;
    u32 entry[2];
    s32 result;
    FSArchiveContext *context;
    u32 offset;
    FsTableReader reader;
    FSArchive *arc;

    arc = file->arc;
    id = file->command.b.word;
    context = arc->context;
    offset = id * 8;
    if (id * 8 >= context->t.fatSize) {
        return 11;
    }
    reader.arc = arc;
    reader.offset = context->t.fat + offset;
    result = FSi_ReadTable(&reader, entry, 8);
    if (result != 0) {
        return result;
    }
    file->command.a.value = entry[0];
    file->command.b.word = entry[1];
    file->command.c.word = id;
    return FSi_TranslateCommand(file, 7, 1);
}
