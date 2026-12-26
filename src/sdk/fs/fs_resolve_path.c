#include "global.h"
#include "types.h"
#include "sdk/fs/fs_api.h"
#include "sdk/fs/fs_archive.h"
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_state.h"
#include "sdk/fs/fs_path.h"
#include "sdk/fs/fs_open.h"

static inline BOOL IsPathSeparator(u8 c) {
    return c == 0x2f || c == 0x5c;
}

// Resolves a path: picks the archive (named "name:" prefix, the current archive for relative or rooted paths), stores the
// directory id the path starts in through `resolved` and, when `buffer` is given, writes the normalised path into it
// ("." and ".." resolved, separators kept as "/", at most FS_PATH_LENGTH bytes). Returns the archive, or NULL when the
// archive is unknown or the buffer overflowed. SJIS lead bytes are skipped as two-byte characters.
FSArchive *FSi_ResolvePath(const char *path, u32 *resolved, u8 *buffer) {
    FSArchive *result;
    s32 length;
    s32 nameEnd;
    s32 segmentLength;
    FSArchive *current;
    s32 overflow;

    length = 0;
    overflow = 0;
    current = fsArchiveState.currentArchive;
    if (current == NULL) {
        fsArchiveState.currentArchive = fsArchiveState.archiveList;
        fsArchiveState.currentDirectory = 0;
        fsArchiveState.currentDirectoryPosition = 0;
        fsArchiveState.currentDirectoryIndex = 0;
        fsCurrentDirectoryPath[0] = 0;
    }
    if ((u8)path[0] == 0x2f || (u8)path[0] == 0x5c) {
        result = fsArchiveState.currentArchive;
        path++;
        if (resolved != NULL) {
            *resolved = 0;
        }
    } else {
        nameEnd = 0;
        for (;;) {
            u8 c = path[nameEnd];
            if (c == 0 || c == 0x2f || c == 0x5c) {
                result = fsArchiveState.currentArchive;
                if (resolved != NULL) {
                    *resolved = fsArchiveState.currentDirectory;
                }
                if (buffer != NULL && fsArchiveState.currentDirectory == 0 && fsCurrentDirectoryPath[0] != 0) {
                    length += FSi_CopySafeString((char *)buffer, 0x104, fsCurrentDirectoryPath, 0x104, &overflow);
                    length += FSi_CopySafeString((char *)buffer + length, 0x104 - length, fsStrSlash, 1, &overflow);
                }
                break;
            }
            if (c == 0x3a) {
                result = FS_FindArchive(path, nameEnd);
                path += nameEnd + 1;
                if ((u8)path[0] == 0x2f || (u8)path[0] == 0x5c) {
                    path++;
                }
                if (resolved != NULL) {
                    *resolved = 0;
                }
                break;
            }
            nameEnd = nameEnd + 1 + ((u32)((c ^ 0x20) - 0xa1) < 0x3c ? 1 : 0);
        }
    }
    if (buffer != NULL) {
        segmentLength = 0;
        if (overflow == 0) {
            do {
                int c = path[segmentLength];
                if (c != 0 && !IsPathSeparator(c & 0xff)) {

                    s32 lead = 0;
                    if ((u32)(((u8)c ^ 0x20) - 0xa1) < 0x3c) {
                        s32 next = path[segmentLength + 1];
                        if (next != 0x7f && (u8)(next - 0x40) <= 0xbc) {
                            lead = 1;
                        }
                    }
                    segmentLength += lead != 0 ? 2 : 1;
                } else {
                    if (segmentLength == 0 || (segmentLength == 1 && path[0] == 0x2e)) {
                    } else if (segmentLength == 2 && path[0] == 0x2e && path[1] == 0x2e) {
                        if (length > 0) {
                            length--;
                        }
                        length = FSi_DecrementSjisPositionToSlash(buffer, length) + 1;
                    } else {
                        length += FSi_CopySafeString((char *)buffer + length, 0x104 - length, path, segmentLength, &overflow);
                        if (c != 0) {
                            length += FSi_CopySafeString((char *)buffer + length, 0x104 - length, fsStrSlash, 1, &overflow);
                        }
                    }
                    if (c == 0) {
                        break;
                    }
                    path += segmentLength + 1;
                    segmentLength = 0;
                }
            } while (overflow == 0);
        }
        buffer[length] = 0;
        FSi_TrimSjisTrailingSlash((char *)buffer);
    }
    if (overflow != 0) {
        result = NULL;
    }
    return result;
}
