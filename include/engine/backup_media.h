#ifndef ENGINE_BACKUP_MEDIA_H
#define ENGINE_BACKUP_MEDIA_H

// Save media (backup) functions used by src/wip/C/backup_media.cpp. The shared declarations (getEepInfo,
// readFromSaveBuffer, Knife_mediaWrite, the saveLoadState global) come from game/rankingsave.h and game/backup.h.
#include "engine/functions.h"
#include "game/rankingsave.h"
#include "game/backup.h"

// saveLoadState viewed as the save load state (game/backup.h). +00 holds the last result code.
#define SAVE_LOAD_STATE (*(SaveLoadState *)&saveLoadState)
#define SAVE_LOAD_RESULT (*(s32 *)&saveLoadState)

extern const u32 saveSignatureText[];   // data table passed to Knife_mediaVerify (0x020d852c)

extern u32 backupAsyncState; // async file state: 1 = write running, 3 = waiting, 4 = done

// C++ functions defined in other units (mangled names in symbols.txt)
u32 Knife_loadSaveFile(u32 slot);
s32 Knife_fatRead(u16 slot, _SAVEHEADER *header);
s32 isAccordData(_SAVEHEADER *header, const u32 *data, s32 size);
s32 FSResultToKnifeFsResult(s32 result);
extern "C" s32 Knife_InitialSaveFileALL(void);
extern "C" s32 NAND_SaveFile(const char *path, void *buffer, u32 size);
extern "C" s32 Knife_mediaVerify(u16 slot, const u32 *data, s32 size);
extern "C" BOOL BackupMediaInitialize(void);

#endif
