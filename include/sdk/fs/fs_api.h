#ifndef SDK_FS_FS_API_H
#define SDK_FS_FS_API_H

// TwlSDK FS library setup (FS_Init, the ROM archive tables) and the Shift-JIS / Unicode path helpers.
#include "types.h"
#include "sdk/os/os_message.h"

// fsInitState: set once FS_Init has run, and once the FAT driver is up.
typedef struct FsInitState {
    u32 fsInitialised;                  // 0x00
    u32 fatInitialised;                 // 0x04
} FsInitState;

// fsOverlayState (0x20 bytes): overlay loading state, set up by FSi_InitOverlay.
typedef struct FsOverlayState {
    u32 unk_00;                         // 0x00
    struct FSArchive *romArchive;       // 0x04: the "rom" archive
    s32 ovt9Offset;                         // 0x08: -1 for boot type 2, else 0
    u32 ovt9Size;                         // 0x0c
    s32 ovt7Offset;                         // 0x10: -1 for boot type 2, else 0
    u32 ovt7Size;                         // 0x14
    const void *digestKey;                  // 0x18: fsDefaultDigestKey
    u32 digestKeyLength;                      // 0x1c: 0x40
} FsOverlayState;

extern FsOverlayState fsOverlayState;
extern const u8 fsDefaultDigestKey[0x40];
extern FsInitState fsInitState;
extern u32 fsUnicodePoolInitialized;               // set once the Unicode buffer pool is initialised
extern void *fsUnicodeQueueMessages[4];          // message storage of the queue below
extern OsMessageQueue fsUnicodeBufferQueue;    // message queue of the Unicode conversion buffers
extern u16 fsUnicodeBuffers[4][0x116];     // the four Unicode conversion buffers

extern char fsStrSlash[]; // "/": appended between path components by FSi_ResolvePath
extern char fsStrDot[]; // "."
extern char fsStrDotDot[]; // ".."
extern char fsStrColon[]; // ":": the archive name separator searched by FSi_GetSpaceToCreateDirectoryEntries
extern char fsStrOverlayRomName[]; // "rom": the ROM archive name looked up by FSi_InitOverlay

#ifdef __cplusplus
extern "C" {
#endif
void FS_Init(u32 dmaNo);
u32 FS_LoadTable(void *mem, u32 size); // loads the file tables of the ROM archive
s32 FSi_DecrementSjisPosition(const char *str, s32 pos);
s32 FSi_DecrementSjisPositionToSlash(const u8 *path, s32 pos);
s32 FSi_TrimSjisTrailingSlash(char *path);
u16 *FSi_GetUnicodeBuffer(const char *path);
void FSi_ReleaseUnicodeBuffer(void *buffer);

void FSi_InitOverlay(void);
s32 FSi_IncrementSjisPositionToSlash(const char *path, s32 pos);

s32 FSi_ComplementDirectory(const char *path, char *buffer);
s32 FS_CreateDirectoryAuto(const char *path, u32 mode);
s32 FS_DeleteDirectoryAuto(const char *path);

// Not decompiled yet.
s32 FSi_GetFullPath(char *buffer, const char *path);
void FS_InitFatDriver(void);
#ifdef __cplusplus
}
#endif

#endif
