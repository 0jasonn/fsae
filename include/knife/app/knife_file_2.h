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

// Knife::File::List: the links of the circular list of Entities (Entity derives from it). The destructors of both
// classes are named slots (dtor, and deletingDtor, which also frees the object) and the constructor of Entity is a
// plain function: real ones would make the compiler emit further copies that the ROM does not have.
class List {
public:
    virtual void *dtor(void);         // takes the node out of its list
    virtual void *deletingDtor(void);
    List *next;                     // 0x04
    List *prev;                     // 0x08
};

// Knife::File::Entity (0xa0 bytes): a list node that reads one file from the archive
class Entity : public List {
public:
    virtual void *dtor(void);
    virtual void *deletingDtor(void);
    BOOL read(void);

    FSFile fsFile;      // 0x0c: FS file handle
    u32 buffer;         // 0x54: block the file is read into
    u32 fileSize;       // 0x58
    u8 path[0x40];      // 0x5c: archive path, written by the constructor
    u8 readDone;        // 0x9c
};

// Knife::File::System (knifeFileSystem): the loader state. queue is the sentinel of the list of entities waiting to be
// read. The thread stack (0x4000 bytes) follows the thread object and ends at m4aSoundWork.
class System {
public:
    static void threadFunction(void *arg);
    static void initialize(u32 flags);
    static void yieldThread(void);
    static Entity *alloc(const char *name);
    static void release(Entity *entity);
    static void allocGroup(u16 group);

    s32 quitRequested;  // 0x00
    u8 unk_04[0x0c];
    List queue;         // 0x10
    OsEvent event;      // 0x1c
    OsMutex mutex;      // 0x28
    OsThread thread;    // 0x40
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

// m4aSoundWork: the sound globals of the m4a code (src/engine/sound/m4a.cpp) with the file records at 0x1c
class FileTable {
public:
    u8 flags;           // 0x00: bit 0: a pause is pending
    u8 archivePlayer[1];// 0x01: Knife::Sound::ArchivePlayer
    u8 delay;           // 0x02: frames until the pending wave id is handled
    u8 unk_03;
    u16 waveId;         // 0x04: number of the song being started
    u8 unk_06[2];
    u8 heap[4];         // 0x08: Knife::Sound::Heap (a static object with a destructor)
    u8 dataManager[4];  // 0x0c: Knife::Sound::DataManager
    void *heapMemory;   // 0x10
    u8 *bitmap;         // 0x14: one bit per song number, set while the number is loaded
    u8 *sequenceBitmap; // 0x18: one bit per sequence from song 0x190 on
    FileRecord *records;
};

// knifeFileSlotInfos: one 8-byte entry per wave slot. waveData is the registered wave data (NULL when free). The word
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
Knife::File::Entity *Knife_File_Entity_ctor(Knife::File::Entity *self, const char *name);
void Knife_File_Entity_fwd_08c75c(Knife::File::Entity *self, const char *name);
u32 Knife_File_Entity_getField58(Knife::File::Entity *self);
void Knife_File_Entity_sync(Knife::File::Entity *self);
// The vtables: the first slot is entry 2.
extern void *_ZTVN5Knife4File6EntityE[];
extern void *_ZTVN5Knife4File4ListE[];
// The destructor of List as a function, for the queue (a static object)
void *_ZN5Knife4File4List4dtorEv(void *self);
u32 Knife_File_Entity_getField54(Knife::File::Entity *self);
u8 Knife_File_Entity_isReadDone(Knife::File::Entity *self);
extern Knife::File::System knifeFileSystem;
extern Knife::File::FileTable m4aSoundWork;
extern Knife::File::Entity *knifeFileSlotEntities[16];
extern Knife::File::SlotInfo knifeFileSlotInfos[16];
}

#endif
