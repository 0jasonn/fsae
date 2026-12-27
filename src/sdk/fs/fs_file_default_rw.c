#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_archive.h"

// Default ReadFile / WriteFile commands: advance the file position and call the archive's access callback.
s32 FSi_ReadFileDefault(FSFile *file) {
    FSArchive *arc;
    u32 pos;
    u32 length;
    void *buffer;
    FSArchiveContext *context;
    arc = file->arc;
    pos = file->property.pos;
    length = file->command.c.word;
    buffer = file->command.a.buffer;
    context = arc->context;

    file->property.pos = pos + length;
    return context->read(arc, buffer, pos, length);
}

// Default WriteFile command: advances the file position and calls the archive's write function.
s32 FSi_WriteFileDefault(FSFile *file) {
    FSArchive *arc;
    u32 pos;
    u32 length;
    void *buffer;
    FSArchiveContext *context;
    arc = file->arc;
    pos = file->property.pos;
    length = file->command.c.word;
    buffer = file->command.a.buffer;
    context = arc->context;

    file->property.pos = pos + length;
    return context->write(arc, buffer, pos, length);
}
