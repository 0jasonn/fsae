#ifndef ENGINE_FS_DIRFILE_API_H
#define ENGINE_FS_DIRFILE_API_H

// Functions defined in src/engine/fs_dirfile*.cpp.

#include "engine/entity.h"

extern "C" {
s32 Fs_ReleaseArchive(void *archive);
void *Fs_GetDirFileOffset(const void *path);
}

#endif
