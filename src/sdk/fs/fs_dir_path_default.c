#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_rom.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/std/std_string.h"

// Default ReadDirectory command: reads the next entry of the directory name table into the FsDirEntry the command
// points at (the name only when the command's second argument is zero).
s32 FSi_ReadDirDefault(FSFile *file) {
    FsDirEntry *entry = (FsDirEntry *)file->command.a.buffer;
    FsTableReader reader;
    u8 header;
    u16 id;
    s32 result;

    reader.arc = file->arc;
    reader.offset = file->dir.pos.position;
    result = FSi_ReadTable(&reader, &header, 1);
    if (result != 0) {
        return result;
    }
    entry->nameLength = header & 0x7f;
    entry->isDirectory = (header >> 7) & 1;
    if (entry->nameLength == 0) {
        return 1;
    }
    if (file->command.b.word == 0) {
        result = FSi_ReadTable(&reader, entry->name, entry->nameLength);
        if (result != 0) {
            return result;
        }
        entry->name[entry->nameLength] = 0;
    } else {
        reader.offset += entry->nameLength;
    }
    if (entry->isDirectory == 0) {
        entry->pos.arc = file->arc;
        entry->pos.id.word = file->dir.pos.id.half.index;
        file->dir.pos.id.half.index++;
    } else {
        result = FSi_ReadTable(&reader, &id, 2);
        if (result == 0) {
            entry->pos.arc = file->arc;
            entry->pos.id.half.ownId = id & 0xfff;
            entry->pos.id.half.index = 0;
            entry->pos.position = 0;
        }
    }
    if (result == 0) {
        file->dir.pos.position = reader.offset;
    }
    return result;
}

// Default FindPath command: walks file->command.path component by component from the directory the file is positioned
// at, with the SeekDirectory / ReadDirectory commands. The position of the last component goes to command.result.
s32 FSi_FindPathDefault(FSFile *file) {
    FsDirEntry entry;
    s32 wantDirectory = file->command.wantDirectory;
    const char *path = file->command.path;
    s32 isDirectory;
    s32 length;
    u32 index;
    s32 difference;
    s32 one = 1;
    s32 zero = 0;
    u32 first;
    u32 second;

    FSi_TranslateCommand(file, 2, 1);
    if (*path != 0) {
        do {
            length = FSi_IncrementSjisPositionToSlash(path, zero);
            isDirectory = 1;
            if (path[length] == 0 && wantDirectory == 0) {
                isDirectory = zero;
            }
            if (length == 0) {
                return 6;
            }
            if (*path == '.') {
                if (length == 1) {
                    path++;
                    goto next;
                }
                if (length == 2 && path[1] == '.') {
                    if (file->dir.pos.id.half.ownId != 0) {
                        FSi_SeekDirDirect(file, file->dir.parent);
                    }
                    path += 2;
                    goto next;
                }
            } else if (*path == '*') {
                break;
            }
            if (length > 0x7f) {
                return 0xb;
            }
            file->command.a.buffer = &entry;
            file->command.b.word = zero;
            for (;;) {
                if (FSi_TranslateCommand(file, 3, one) != 0) {
                    return 0xb;
                }
                if (isDirectory != (s32)entry.isDirectory || length != (s32)entry.nameLength) {
                    continue;
                }
                difference = zero;
                for (index = 0; index < length; index++) {
                    first = (s8)path[index];
                    second = (s8)entry.name[index];
                    first = (u8)(first - 'A');
                    second = (u8)(second - 'A');
                    if (first <= 25) {
                        first += 0x20;
                    }
                    if (second <= 25) {
                        second += 0x20;
                    }
                    difference = first - second;
                    if (difference != 0) {
                        break;
                    }
                }
                if (difference == 0) {
                    break;
                }
            }
            if (isDirectory != 0) {
                file->seek = entry.pos;
                path += length;
                FSi_TranslateCommand(file, 2, one);
            } else {
                if (wantDirectory != 0) {
                    return 0xb;
                }
                file->command.result->head = entry.pos.head;
                return 0;
            }
next:
            path += (*path != 0);
        } while (*path != 0);
    }
    if (wantDirectory == 0) {
        return 0xb;
    }
    *file->command.result = file->dir.pos;
    return 0;
}

// Default GetPath command: builds the full path ("archive:/dir/dir/name") of the file or directory the command's file
// is positioned at, back to front. The length of the path (with the terminator) and the id of the parent directory go
// to the command's result words; the path itself is written when the buffer the command supplied is large enough.
s32 FSi_GetPathDefault(FSFile *file) {
    FSArchive *arc = file->arc;
    FsDirEntry entry;
    FSFile dir;
    u32 fileId;
    u32 dirId;
    u32 current;
    u32 index;
    u32 directoryCount;
    u32 length;
    u32 copyLength;
    u32 position;
    u32 nameLength;
    char *buffer;
    const char *name;
    s32 offset;
    s32 isDirectory;

    FS_InitFile(&dir);
    dir.arc = arc;
    isDirectory = (file->stat & 0x20) != 0;
    if (isDirectory) {
        dirId = file->dir.pos.id.half.ownId;
        fileId = 0x10000;
    } else {
        index = 0;
        fileId = file->property.id;
        directoryCount = 0;
        dirId = 0x10000;
        do {
            FSi_SeekDirDirect(&dir, index);
            if (index == 0) {
                directoryCount = dir.dir.parent;
            }
            dir.command.a.buffer = &entry;
            dir.command.b.word = 1;
            if (FSi_TranslateCommand(&dir, 3, 1) == 0) {
                do {
                    if (entry.isDirectory == 0 && entry.pos.id.word == fileId) {
                        dirId = dir.dir.pos.id.half.ownId;
                        break;
                    }
                } while (FSi_TranslateCommand(&dir, 3, 1) == 0);
            }
            if (dirId != 0x10000) {
                break;
            }
            index++;
        } while (index < directoryCount);
    }
    if (dirId == 0x10000) {
        file->command.c.half.lo = 0;
        return 0xb;
    }
    current = dirId;
    length = STD_GetStringLength(FS_GetArchiveName(arc)) + 2;
    FSi_SeekDirDirect(&dir, dirId);
    if (fileId != 0x10000) {
        length += entry.nameLength;
    }
    if (dirId != 0) {
        do {
            FSi_SeekDirDirect(&dir, dir.dir.parent);
            dir.command.a.buffer = &entry;
            dir.command.b.word = 1;
            if (FSi_TranslateCommand(&dir, 3, 1) == 0) {
                do {
                    if (entry.isDirectory != 0 && entry.pos.id.half.ownId == current) {
                        length += entry.nameLength + 1;
                        break;
                    }
                } while (FSi_TranslateCommand(&dir, 3, 1) == 0);
            }
            current = dir.dir.pos.id.half.ownId;
        } while (current != 0);
    }
    buffer = (char *)file->command.a.buffer;
    file->command.c.half.lo = length + 1;
    file->command.c.half.hi = dirId;
    if (buffer != NULL && file->command.b.word >= file->command.c.half.lo) {
        position = file->command.c.half.lo;
        name = FS_GetArchiveName(arc);
        nameLength = STD_GetStringLength(name);
        offset = 0;
        MI_CpuCopy8(name, buffer + offset, nameLength);
        offset += nameLength;
        MI_CpuCopy8(fsStrColonSlash, buffer + offset, 2);
        offset += 2;
        FSi_SeekDirDirect(&dir, dirId);
        if (fileId != 0x10000) {
            dir.command.a.buffer = &entry;
            dir.command.b.word = 0;
            if (FSi_TranslateCommand(&dir, 3, 1) == 0) {
                do {
                    if (entry.isDirectory == 0 && entry.pos.id.word == fileId) {
                        break;
                    }
                } while (FSi_TranslateCommand(&dir, 3, 1) == 0);
            }
            copyLength = entry.nameLength + 1;
            MI_CpuCopy8(entry.name, buffer + position - copyLength, copyLength);
            position -= copyLength;
        } else {
            buffer[position - 1] = 0;
            position--;
        }
        if (dirId != 0) {
            do {
                FSi_SeekDirDirect(&dir, dir.dir.parent);
                dir.command.a.buffer = &entry;
                dir.command.b.word = 0;
                buffer[position - 1] = '/';
                position--;
                if (FSi_TranslateCommand(&dir, 3, 1) == 0) {
                    do {
                        if (entry.isDirectory != 0 && entry.pos.id.half.ownId == dirId) {
                            copyLength = entry.nameLength;
                            MI_CpuCopy8(entry.name, buffer + position - copyLength, copyLength);
                            position -= copyLength;
                            break;
                        }
                    } while (FSi_TranslateCommand(&dir, 3, 1) == 0);
                }
                dirId = dir.dir.pos.id.half.ownId;
            } while (dirId != 0);
        }

    }
    return 0;
}
