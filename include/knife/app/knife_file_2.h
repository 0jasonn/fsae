#ifndef KNIFE_APP_KNIFE_FILE_2_H
#define KNIFE_APP_KNIFE_FILE_2_H

#include "types.h"
#include "sdk/snd/snd_command.h"  // TwlSDK SND command API (and OS_InitMutex)
#include "sdk/fs/fs_file.h"
#include "sdk/fs/fs_api.h"
#include "sdk/os/os_event.h"
#include "sdk/os/os_mutex.h"
#include "sdk/os/os_thread.h"
#include "engine/gz_memory.h"

namespace Knife {
namespace File {

class Entity;

// Knife::File::List: the links of the circular list of Entities (Entity derives from it). A node that is in no list
// links to itself.
class List {
public:
    List() {
        next = this;
        prev = this;
    }
    virtual ~List() {
        remove();
    }
    bool isEmpty(void) const {
        return this == next;
    }
    // Takes the node out of its list
    void remove(void) {
        next->prev = prev;
        prev->next = next;
        prev = this;
        next = this;
    }
    // Puts node in front of this one: at the end of the list when this is the sentinel
    void insert(List *node) {
        node->next = prev->next;
        node->prev = prev;
        prev->next = node;
        prev = node;
    }

    List *next; // 0x04
    List *prev; // 0x08
};

// Knife::File::Entity (0xa0 bytes): a list node that reads one file from the archive
class Entity : public List {
public:
    Entity(const char *name);
    virtual ~Entity();
    BOOL read(void);

    FSFile fsFile;      // 0x0c: FS file handle
    u32 buffer;         // 0x54: block the file is read into
    u32 fileSize;       // 0x58
    u8 path[0x40];      // 0x5c: archive path, written by the constructor
    u8 readDone;        // 0x9c
};

// Knife::File::System: the loader thread and its queue (knife_file_system.cpp)
class System {
public:
    static void threadFunction(void *arg);
    static void initialize(u32 flags);
    static void yieldThread(void);
    static Entity *alloc(const char *name);
    static void release(Entity *entity);
};

// One record of the file table, 0x30 bytes each: how the wave of the file is played (m4aSongNumLoadAndStart), valid
// flag at 0x14, file name at 0x15
class FileRecord {
public:
    s32 loopStart;      // 0x00
    s32 loopEnd;        // 0x04
    s32 loopCount;      // 0x08
    s32 pitch;          // 0x0c
    u16 volume;         // 0x10
    u8 stereo;          // 0x12: nonzero: the song has a left and a right wave (two records and two slots)
    u8 format;          // 0x13: NNSSndWaveFormat
    u8 valid;
    char name[0x1b];
};

// One 8-byte entry per wave slot. waveData is the registered wave data (NULL when free). The word
// at 0x04 has the registered flag in bits 0-7 and the lock flag in bits 8-15 (both signed bytes).
class SlotInfo {
public:
    void *waveData;     // 0x00
    s32 registered : 8; // 0x04 bits 0-7
    s32 lockFlag : 8;   // 0x04 bits 8-15
    u32 unk_04 : 16;    // 0x04 bits 16-31
};

}
}

extern "C" {
// TwlSDK and engine functions the Knife file loader calls
// OS_CreateThread, OS_WakeupThreadDirect, OS_ExitThread, OS_YieldThread: sdk/os/os_thread.h.
void Stub_EmptyC(void);
void Knife_File_Entity_fwd_08c75c(Knife::File::Entity *self, const char *name);
u32 Knife_File_Entity_getField58(Knife::File::Entity *self);
void Knife_File_Entity_sync(Knife::File::Entity *self);
u32 Knife_File_Entity_getField54(Knife::File::Entity *self);
u8 Knife_File_Entity_isReadDone(Knife::File::Entity *self);
}

#endif
