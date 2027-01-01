#include "engine/functions.h"
#include "engine/gz_memory.h"
#include "global.h"
#include "types.h"
#include "knife/app/knife_file_2.h"

// Knife::File::System: the thread that reads the queued file entities.

// Placement form of operator new: constructs an entity in an allocated block, if there is one.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

namespace Knife {
namespace File {

static List queue; // sentinel of the list of entities waiting to be read
static s32 quitRequested;
static OsEvent queueEvent; // signalled when an entity is put into the empty queue
static OsMutex queueMutex;
static OsThread thread;
static u8 threadStack[0x4000];

// System::threadFunction (0x0208c894): the loader thread. Waits until an entity is queued, takes the first one off the
// queue, reads it and yields, until quitRequested is set. Then the thread exits.
void System::threadFunction(void *arg) {
    Entity *entity;
    BOOL empty;

    if (quitRequested == 0) {
        do {
            for (;;) {
                OS_LockMutex(&queueMutex);
                empty = queue.isEmpty();
                OS_UnlockMutex(&queueMutex);
                if (!empty) {
                    break;
                }
                Os_WaitEventExWrap(&queueEvent, 1, 0);
                OS_ClearEvent(&queueEvent, 1);
            }
            OS_LockMutex(&queueMutex);
            entity = (Entity *)queue.next;
            entity->remove();
            OS_UnlockMutex(&queueMutex);
            entity->read();
            yieldThread();
        } while (quitRequested == 0);
    }
    OS_ExitThread();
}

// System::initialize (0x0208c968): clears the quit flag, sets up the file system and the archive tables, enables the
// IRQ mask for flags, and starts the loader thread
void System::initialize(u32 flags) {
    s32 tableSize;
    void *tableBuf;

    quitRequested = 0;
    FS_Init(flags);
    tableSize = FS_LoadTable(0, 0);
    tableBuf = GlobalAlloc(tableSize);
    FS_LoadTable(tableBuf, tableSize);
    OS_EnableIrqMask((flags & 0x10 ? 0x10000000 : 0x100) << (flags & 3));
    OS_InitMutex(&queueMutex);
    OS_InitEvent(&queueEvent);
    OS_CreateThread(&thread, System::threadFunction, 0, threadStack + sizeof(threadStack), sizeof(threadStack),
                    OS_GetThreadPriority(OSi_ThreadInfo.current));
    OS_WakeupThreadDirect(&thread);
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

    entity = ::new (GlobalAlloc(sizeof(Entity))) Entity(name);
    OS_LockMutex(&queueMutex);
    wasEmpty = queue.isEmpty();
    queue.insert(entity);
    if (wasEmpty) {
        OS_SignalEvent(&queueEvent, 1);
    }
    OS_UnlockMutex(&queueMutex);
    return entity;
}

// System::release (0x0208cad0): destroys an entity and frees it
void System::release(Entity *entity) {
    if (entity != NULL) {
        entity->~Entity();
        GlobalFree(entity);
    }
}

}
}
