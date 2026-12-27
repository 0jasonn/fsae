#include "global.h"
#include "types.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_open.h"

// Creates a file at path with mode; returns TRUE on success.
s32 FS_CreateFile(const char *path, u32 mode) {
    u32 resolved;
    u8 buffer[0x118];
    FsPathArgsEx args;
    FSFile file;
    FSArchive *arc;
    s32 result;

    result = 0;
    resolved = 0;
    arc = FSi_ResolvePath(path, &resolved, buffer);
    if (arc != NULL) {
        FS_InitFile(&file);
        file.arc = arc;
        file.argument = &args;
        args.resolved = resolved;
        args.buffer = buffer;
        args.extra = mode;
        result = FSi_SendCommand(&file, 0x14, 1);
    }
    return result;
}

// Deletes the file at path; returns TRUE on success.
s32 FS_DeleteFile(const char *path) {
    u32 resolved;
    u8 buffer[0x118];
    FSFile file;
    FsPathArgs args;
    FSArchive *arc;
    s32 result;

    result = 0;
    resolved = 0;
    arc = FSi_ResolvePath(path, &resolved, buffer);
    if (arc != NULL) {
        FS_InitFile(&file);
        file.arc = arc;
        file.argument = &args;
        args.resolved = resolved;
        args.buffer = buffer;
        result = FSi_SendCommand(&file, 0x15, 1);
    }
    return result;
}

// Fills the information structure of the file or directory at path; returns TRUE on success.
s32 FS_GetPathInfo(const char *path, void * extra) {
    u32 resolved;
    u8 buffer[0x118];
    FsPathArgsEx args;
    FSFile file;
    FSArchive *arc;
    s32 result;

    result = 0;
    resolved = 0;
    arc = FSi_ResolvePath(path, &resolved, buffer);
    if (arc != NULL) {
        FS_InitFile(&file);
        file.arc = arc;
        file.argument = &args;
        args.resolved = resolved;
        args.buffer = buffer;
        args.extra = (u32)extra;
        result = FSi_SendCommand(&file, 0x17, 1);
    }
    return result;
}

// Creates a directory at path; returns TRUE on success.
s32 FS_CreateDirectory(const char *path, u32 extra) {
    u32 resolved;
    u8 buffer[0x118];
    FsPathArgsEx args;
    FSFile file;
    FSArchive *arc;
    s32 result;

    result = 0;
    resolved = 0;
    arc = FSi_ResolvePath(path, &resolved, buffer);
    if (arc != NULL) {
        FS_InitFile(&file);
        file.arc = arc;
        file.argument = &args;
        args.resolved = resolved;
        args.buffer = buffer;
        args.extra = (u32)extra;
        result = FSi_SendCommand(&file, 0x19, 1);
    }
    return result;
}

// Deletes the directory at path; returns TRUE on success.
s32 FS_DeleteDirectory(const char *path) {
    u32 resolved;
    u8 buffer[0x118];
    FSFile file;
    FsPathArgs args;
    FSArchive *arc;
    s32 result;

    result = 0;
    resolved = 0;
    arc = FSi_ResolvePath(path, &resolved, buffer);
    if (arc != NULL) {
        FS_InitFile(&file);
        file.arc = arc;
        file.argument = &args;
        args.resolved = resolved;
        args.buffer = buffer;
        result = FSi_SendCommand(&file, 0x1a, 1);
    }
    return result;
}
