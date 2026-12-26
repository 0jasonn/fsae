#ifndef SDK_FS_FS_STATE_H
#define SDK_FS_FS_STATE_H

// TwlSDK FS global state (fsArchiveState): the registered archive list, the current directory and the name buffers of
// archives with names longer than three characters.
#include "types.h"

struct FSArchive;

#define FS_ARCHIVE_NAME_BUFFERS 16
#define FS_ARCHIVE_NAME_LENGTH 16
#define FS_PATH_LENGTH 0x104

typedef struct FsState {
    struct FSArchive *archiveList;      // 0x00: first registered archive
    struct FSArchive *currentArchive;   // 0x04: archive of the current directory
    u16 currentDirectory;               // 0x08: directory id in that archive
    u16 currentDirectoryIndex;                         // 0x0a
    u32 currentDirectoryPosition;                         // 0x0c
} FsState; // 0x10 bytes (the archive name buffers at 0x02128934 are a separate symbol in the ROM: its own literal-pool word)

extern FsState fsArchiveState;
// Address of the archive list head: FS_RegisterArchiveName / FS_ReleaseArchiveName load it through a second literal-pool word, so the source
// reaches it through a second symbol. Needs `FSi_ArchiveListHead = 0x02128924;` in config/eur/arm9/linker_symbols.lcf.
extern struct FSArchive *FSi_ArchiveListHead;
// Names of archives longer than three characters, 16 slots of 16 bytes.
extern char fsArchiveNameTable[FS_ARCHIVE_NAME_BUFFERS][FS_ARCHIVE_NAME_LENGTH];
extern char fsCurrentDirectoryPath[FS_PATH_LENGTH]; // current directory path

#endif
