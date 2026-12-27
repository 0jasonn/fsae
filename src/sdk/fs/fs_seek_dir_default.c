#include "global.h"
#include "types.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_command.h"
#include "sdk/fs/fs_rom.h"

// Default SeekDirectory command: reads the directory table entry and sets the open directory to the wanted position, or
// to its first entry.
s32 FSi_SeekDirDefault(FSFile *file) {
    FSArchive *arc;
    FSArchiveContext *context;
    FSDirPos *seek;
    FsDirectoryTableEntry entry;
    FsTableReader reader;
    s32 result;

    arc = file->arc;
    seek = &file->seek;
    context = arc->context;
    reader.arc = arc;
    reader.offset = context->t.fnt + seek->id.half.ownId * 8;
    result = FSi_ReadTable(&reader, &entry, 8);
    if (result == 0) {
        file->dir.pos = *seek;
        if (seek->id.half.index == 0 && seek->position == 0) {
            file->dir.pos.id.half.index = entry.firstId;
            file->dir.pos.position = context->t.fnt + entry.offset;
        }
        file->dir.parent = entry.parentId & 0xfff;
    }
    return result;
}
