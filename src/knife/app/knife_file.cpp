#include "engine/functions.h"
#include "engine/sound/m4a.h"
#include "global.h"
#include "types.h"
#include "knife/app/knife_file_2.h"

// Knife file loader (module knife_file). Address -> name:
//   0x0208c6b4 to 0x0208c7ac: Knife::File::Entity constructor, destructors, field accessors and sync
//   0x0208c7ac to 0x0208cb74: Knife::File::Entity::read, the List dtors and the Knife::File::System loader
//   0x0208cb74 to 0x0208cda4: m4aLoadWaveData, the m4a wave data registry (Lock/Unlock/Regist/ReleaseWaveData) and
//   m4aLoadingCheck
// The List dtors stay plain extern "C" functions: their D0/D1 mangled names cannot be resolved to symbols.txt yet.

// Knife::File::Entity constructor, destructors, the field accessors and sync (0x0208c6b4 to 0x0208c7ac).

Knife::File::Entity *Knife_File_Entity_ctor(Knife::File::Entity *self, const char *name) {
    self->prev = self;
    *(void **)self = Knife_File_Entity_vtable;
    self->next = self;
    self->readDone = 0;
    FS_InitFile(&self->fsFile);
    Knife_File_Entity_fwd_08c75c(self, name);
    return self;
}

void Knife_File_Entity_dtor_Entity_08c6f4(Knife::File::Entity *self) {
    *(void **)self = Knife_File_List_vtable;
    self->next->prev = self->prev;
    self->prev->next = self->next;
    self->prev = self;
    self->next = self;
}

Knife::File::Entity *Knife_File_Entity_dtor_Entity_08c720(Knife::File::Entity *self) {
    *(void **)self = Knife_File_List_vtable;
    self->next->prev = self->prev;
    self->prev->next = self->next;
    self->prev = self;
    self->next = self;
    operator delete(self);
    return self;
}

void Knife_File_Entity_fwd_08c75c(Knife::File::Entity *self, const char *name) {
    Str_Copy((u8 *)self->path, (const u8 *)name);
}

u32 Knife_File_Entity_getField54(Knife::File::Entity *self) {
    return self->buffer;
}

u32 Knife_File_Entity_getField58(Knife::File::Entity *self) {
    return self->fileSize;
}

u8 Knife_File_Entity_isReadDone(Knife::File::Entity *self) {
    return self->readDone;
}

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

// List::~List, deleting dtor (0x0208c82c): unlinks the node, leaves the List vtable and frees it
extern "C" Knife::File::List *Knife_File_List_dtor_List_08c82c(Knife::File::List *self);
Knife::File::List *Knife_File_List_dtor_List_08c82c(Knife::File::List *self) {
    *(void **)self = Knife_File_List_vtable;
    self->next->prev = self->prev;
    self->prev->next = self->next;
    self->prev = self;
    self->next = self;
    operator delete(self);
    return self;
}

// List::~List, base dtor (0x0208c868): unlinks the node and leaves the List vtable
extern "C" void Knife_File_List_dtor_List_08c868(Knife::File::List *self);
void Knife_File_List_dtor_List_08c868(Knife::File::List *self) {
    *(void **)self = Knife_File_List_vtable;
    self->next->prev = self->prev;
    self->prev->next = self->next;
    self->prev = self;
    self->next = self;
}

namespace Knife {
namespace File {

// System::threadFunction (0x0208c894): the loader thread. Waits until an entity is queued, takes the first one off the
// queue, reads it and yields, until quitRequested is set. Then the thread exits.
void System::threadFunction(void *arg) {
    Entity *entity;
    BOOL empty;

    if (knifeFileSystem.quitRequested == 0) {
        do {
            for (;;) {
                OS_LockMutexFromWToR(&knifeFileSystem.mutex);
                empty = (List *)&knifeFileSystem.queue == knifeFileSystem.queue.next;
                OS_UnlockMutex(&knifeFileSystem.mutex);
                if (!empty) {
                    break;
                }
                Os_WaitEventExWrap(&knifeFileSystem.event, 1, 0);
                OS_ClearEvent(&knifeFileSystem.event, 1);
            }
            OS_LockMutexFromWToR(&knifeFileSystem.mutex);
            entity = (Entity *)knifeFileSystem.queue.next;
            entity->next->prev = entity->prev;
            entity->prev->next = entity->next;
            entity->prev = entity;
            entity->next = entity;
            OS_UnlockMutex(&knifeFileSystem.mutex);
            entity->read();
            yieldThread();
        } while (knifeFileSystem.quitRequested == 0);
    }
    OS_ExitThread();
}

// System::initialize (0x0208c968): clears the quit flag, sets up the file system and the archive tables, enables the
// IRQ mask for flags, and starts the loader thread
void System::initialize(u32 flags) {
    s32 tableSize;
    void *tableBuf;

    knifeFileSystem.quitRequested = 0;
    FS_Init(flags);
    tableSize = WBT_SetPacketSize(0, 0);
    tableBuf = GlobalAlloc(tableSize);
    WBT_SetPacketSize(tableBuf, tableSize);
    OS_EnableIrqMask((flags & 0x10 ? 0x10000000 : 0x100) << (flags & 3));
    OS_InitMutex(&knifeFileSystem.mutex);
    OS_InitEvent(&knifeFileSystem.event);
    OS_CreateThread(&knifeFileSystem.thread, System::threadFunction, 0, &m4aSoundWork, 0x4000,
                    Obj_GetField70(OSi_ThreadInfo.current));
    OS_WakeupThreadDirect(&knifeFileSystem.thread);
    Stub_EmptyC();
}

// System::yieldThread (0x0208ca28): tail call to OS_YieldThread
void System::yieldThread(void) {
    ((void (*)(void))OS_YieldThread)();
}

// System::alloc (0x0208ca34): news an Entity (0xa0 bytes) for the name and appends it to the queue. The loader thread
// is signalled when the queue was empty.
Entity *System::alloc(const char *name) {
    Entity *entity;
    BOOL wasEmpty;

    entity = (Entity *)GlobalAlloc(0xa0);
    if (entity != NULL) {
        entity = Knife_File_Entity_ctor(entity, name);
    }
    OS_LockMutexFromWToR(&knifeFileSystem.mutex);
    wasEmpty = (List *)&knifeFileSystem.queue == knifeFileSystem.queue.next;
    entity->next = knifeFileSystem.queue.prev->next;
    entity->prev = knifeFileSystem.queue.prev;
    knifeFileSystem.queue.prev->next = entity;
    knifeFileSystem.queue.prev = entity;
    if (wasEmpty) {
        OS_SignalEvent(&knifeFileSystem.event, 1);
    }
    OS_UnlockMutex(&knifeFileSystem.mutex);
    return entity;
}

// System::release (0x0208cad0): destroys an entity through its vtable (slot 0) and frees it
void System::release(Entity *entity) {
    if (entity != NULL) {
        entity->virtualDtor();
        GlobalFree(entity);
    }
}

// System::allocGroup (0x0208caf4, provisional name): for the two slots of a group, allocates an entity for each valid
// record whose slot is empty
void System::allocGroup(u16 group) {
    u16 i;
    u16 index;
    FileRecord *record;

    for (i = 0; i < 2; i++) {
        index = (u16)(i + group * 2);
        record = &m4aSoundWork.records[index];
        if (record->valid != 0) {
            if (knifeFileSlotInfos[index].waveData == NULL && knifeFileSlotEntities[index] == NULL) {
                knifeFileSlotEntities[index] = alloc(record->name);
            }
        }
    }
}

}
}

// m4aLoadWaveData (0x0208cb74): the group ID starts at 0x1ea; declared in functions.h
// The name m4aLoadWaveData is provisional.
void m4aLoadWaveData(u16 id) {
    ((void (*)(u16))Knife::File::System::allocGroup)((u16)(id - 0x1ea));
}

// m4aLockWaveData (0x0208cb94): sets the lock flag of the second slot of the pair and copies it to the first
void m4aLockWaveData(u16 id) {
    int first;
    Knife::File::SlotInfo *a;
    Knife::File::SlotInfo *b;

    first = (id - 0x1ea) * 2;
    a = &knifeFileSlotInfos[first];
    b = &knifeFileSlotInfos[first + 1];
    b->lockFlag = 1;
    a->lockFlag = b->lockFlag;
}

// m4aUnlockWaveData (0x0208cbe8): clears the lock flag of the pair, as m4aLockWaveData sets it
void m4aUnlockWaveData(u16 id) {
    int first;
    Knife::File::SlotInfo *a;
    Knife::File::SlotInfo *b;

    first = (id - 0x1ea) * 2;
    a = &knifeFileSlotInfos[first];
    b = &knifeFileSlotInfos[first + 1];
    b->lockFlag = 0;
    a->lockFlag = b->lockFlag;
}

// m4aRegistWaveData (0x0208cc38): stores the wave data in slot 2 * index + which and marks it registered
void m4aRegistWaveData(s32 index, s32 which, const void *waveData) {
    Knife::File::SlotInfo *slot;

    slot = &knifeFileSlotInfos[which + index * 2];
    slot->waveData = (void *)waveData;
    slot->registered = 1;
}

// m4aReleaseWaveData (0x0208cc60): frees the wave data of slot 2 * index + which, unless the slot is locked or still
// registered, and only when its file record is valid
extern "C" void m4aReleaseWaveData(s32 index, s32 which);
void m4aReleaseWaveData(s32 index, s32 which) {
    s32 slot;

    slot = which + index * 2;
    if (m4aSoundWork.records[slot].valid == 0) {
        return;
    }
    if (knifeFileSlotInfos[slot].waveData == NULL) {
        return;
    }
    if (knifeFileSlotInfos[slot].lockFlag != 0) {
        return;
    }
    if (knifeFileSlotInfos[slot].registered != 0) {
        return;
    }
    GlobalFree(knifeFileSlotInfos[slot].waveData);
    knifeFileSlotInfos[slot].waveData = NULL;
}

// m4aLoadingCheck (0x0208ccc8): polls the two wave files of a sound group. TRUE when the group has nothing to load or
// both files have been read; then their data is registered as the group's wave data and the loaders are released.
#pragma opt_propagation off
BOOL m4aLoadingCheck(s32 group) {
    s32 first;
    Knife::File::Entity *none = NULL;
    Knife::File::Entity **table = knifeFileSlotEntities;
    s32 index;
    s32 i;
    s32 second;
    index = group - 0x1ea;
    first = index * 2;
    if (table[first] == NULL && table[second = first + 1] == NULL) {
        return TRUE;
    }
    if (table[first] != NULL && !Knife_File_Entity_isReadDone(table[first])) {
        return FALSE;
    }
    second = first + 1;
    if (table[second] != NULL && !Knife_File_Entity_isReadDone(table[second])) {
        return FALSE;
    }
    if (table[first] != NULL) {
        m4aRegistWaveData(index, 0, (const void *)Knife_File_Entity_getField54(table[first]));
    }
    if (table[second] != NULL) {
        m4aRegistWaveData(index, 1, (const void *)Knife_File_Entity_getField54(table[second]));
    }
    i = 0;
    do {
        Knife::File::System::release(table[first + i]);
        table[first + i] = none;
    } while (++i < 2);
    return TRUE;
}
#pragma opt_propagation reset
