#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/app/knife_file_2.h"

// Knife::File::Entity: a file that the loader thread (knife_file_system.cpp) reads into memory.

namespace Knife {
namespace File {

Entity::Entity(const char *name) {
    readDone = 0;
    FS_InitFile(&fsFile);
    Knife_File_Entity_fwd_08c75c(this, name);
}

Entity::~Entity() {
}

}
}

// Sets the path to name.
void Knife_File_Entity_fwd_08c75c(Knife::File::Entity *self, const char *name) {
    Str_Copy((u8 *)self->path, (const u8 *)name);
}

// Returns the address of the file data.
u32 Knife_File_Entity_getField54(Knife::File::Entity *self) {
    return self->buffer;
}

// Returns the file size.
u32 Knife_File_Entity_getField58(Knife::File::Entity *self) {
    return self->fileSize;
}

// Returns nonzero once the loader thread has tried to read the file.
u8 Knife_File_Entity_isReadDone(Knife::File::Entity *self) {
    return self->readDone;
}

// Yields until the loader thread has read the file.
void Knife_File_Entity_sync(Knife::File::Entity *self) {
    if (self->readDone == 0) {
        do {
            Knife::File::System::yieldThread();
        } while (self->readDone == 0);
    }
}

namespace Knife {
namespace File {

// Entity::read (0x0208c7ac): if the path exists, reads the whole file into a block from EL_GetGlobalAdr. readDone is
// set either way. Returns whether the read finished.
BOOL Entity::read(void) {
    BOOL ok = FALSE;

    if (FS_FindDir(&fsFile, (const char *)path) != FALSE) {
        fileSize = FS_GetFileLength(&fsFile);
        buffer = (u32)EL_GetGlobalAdr(fileSize, 0x20);
        if (buffer != 0) {
            if (FS_ReadFileAsync(&fsFile, (void *)buffer, fileSize) == fileSize) {
                if (FS_WaitAsync(&fsFile) != FALSE) {
                    ok = TRUE;
                }
            }
        }
        FS_CloseFile(&fsFile);
    }
    readDone = 1;
    return ok;
}

}
}
