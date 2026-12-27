#include "sdk/os/os_arena.h"
#include "sdk/os/device_flags_api.h"
#include "global.h"
#include "types.h"
#include "sdk/os/os_irq_state.h"
#include "sdk/os/os_arena_init.h"
#include "sdk/os/os_interrupts.h"

// OS arena: boot set-up (OS_InitArena, OS_InitArenaEx), the arena bound accessors, the initial arena bounds
// (OS_GetInitArenaHi, OS_GetInitArenaLo) and the arena and heap allocation.

// Arena set-up at boot.
void OS_InitArena(void) {
    s32 zero;
    s32 id;

    if (OSi_ArenaState.initialized != 0) {
        return;
    }
    zero = 0;
    OSi_ArenaState.initialized = 1;
    OS_SetArenaHi(zero, OS_GetInitArenaHi(zero));
    OS_SetArenaLo(zero, OS_GetInitArenaLo(zero));
    id = 2;
    OS_SetArenaLo(id, (void *)zero);
    OS_SetArenaHi(id, (void *)zero);
    id = 3;
    OS_SetArenaHi(id, OS_GetInitArenaHi(id));
    OS_SetArenaLo(id, OS_GetInitArenaLo(id));
    id = 4;
    OS_SetArenaHi(id, OS_GetInitArenaHi(id));
    OS_SetArenaLo(id, OS_GetInitArenaLo(id));
    id = 5;
    OS_SetArenaHi(id, OS_GetInitArenaHi(id));
    OS_SetArenaLo(id, OS_GetInitArenaLo(id));
    id = 6;
    OS_SetArenaHi(id, OS_GetInitArenaHi(id));
    OS_SetArenaLo(id, OS_GetInitArenaLo(id));
}

// Sets up the arena in the extended main memory and its protection region.
void OS_InitArenaEx(void) {
    s32 id;

    OS_GetConsoleType();
    id = 2;
    OS_SetArenaHi(id, OS_GetInitArenaHi(id));
    OS_SetArenaLo(id, OS_GetInitArenaLo(id));
    OSi_SetMainExProtectionRegion();
}

// Returns the current upper bound of arena id.
void *OS_GetArenaHi(s32 id) {
    return ((void **)0x02fffdc4)[id];
}

// Returns the current lower bound of arena id.
void *OS_GetArenaLo(s32 id) {
    return ((void **)0x02fffda0)[id];
}

// Upper bound of each arena at boot.
void *OS_GetInitArenaHi(s32 id) {
    switch (id) {
    case 0:
        return (void *)0x2f80000;
    case 2:
        if (OSi_ArenaState.hasExtendedMemory == 0) {
            return 0;
        }
        if ((OS_GetConsoleType() & 0xf) == 4) {
            return 0;
        }
        return (void *)0xdf00000;
    case 3:
        return (void *)0x2000000;
    case 4: {
        u32 dtcm = (u32)&SDK_AUTOLOAD_DTCM_START;
        u32 irqTop = dtcm + 0x3f80 - (u32)SDK_IRQ_STACKSIZE;
        s32 sysStack = (s32)SDK_SYS_STACKSIZE;
        if (sysStack == 0) {
            if (dtcm < 0x2fe0a00) {
                dtcm = 0x2fe0a00;
            }
            return (void *)dtcm;
        }
        if (sysStack < 0) {
            return (void *)(0x2fe0a00 - sysStack);
        }
        return (void *)(irqTop - sysStack);
    }
    case 5:
        return (void *)0x2fff680;
    case 6:
        return (void *)0x3040000;
    default:
        return 0;
    }
}

// Returns the lower bound of each arena at boot. 0x0d000000 comes from the linker symbol SDK_SECTION_ARENA_EX_START,
// because the ROM has a relocation there.
void *OS_GetInitArenaLo(s32 id) {
    switch (id) {
    case 0:
        return (void *)0x21bfc60;
    case 2:
        if (OSi_ArenaState.hasExtendedMemory == 0) {
            return 0;
        }
        if ((OS_GetConsoleType() & 0xf) == 4) {
            return 0;
        }
        return SDK_SECTION_ARENA_EX_START;
    case 3:
        return (void *)0x1ff82c0;
    case 4:
        return (void *)0x2fe0a00;
    case 5:
        return (void *)0x2fff000;
    case 6:
        return (void *)0x3040000;
    default:
        return 0;
    }
}

// Sets the upper bound of arena id.
void OS_SetArenaHi(s32 id, void *hi) {
    ((void **)0x02fffdc4)[id] = hi;
}

// Sets the lower bound of arena id.
void OS_SetArenaLo(s32 id, void *lo) {
    ((void **)0x02fffda0)[id] = lo;
}

// Takes size bytes (rounded up to align) from the low end of arena id; returns NULL if the arena is unset or too small.
void *OS_AllocFromArenaLo(s32 id, u32 size, u32 align) {
    u32 lo = (u32)OS_GetArenaLo(id);
    u32 start;
    u32 end;
    if (lo == 0) {
        return NULL;
    }
    start = (lo + align - 1) & ~(align - 1);
    end = start + size;
    end = (end + align - 1) & ~(align - 1);
    if (end > (u32)OS_GetArenaHi(id)) {
        return NULL;
    }
    OS_SetArenaLo(id, (void *)end);
    return (void *)start;
}

// Pushes cell onto the front of the doubly linked list and returns the new head.
OsHeapCell *DLAddFront(OsHeapCell *list, OsHeapCell *cell) {
    cell->next = list;
    cell->prev = NULL;
    if (list != NULL) {
        list->prev = cell;
    }
    return cell;
}

// Unlinks cell from list and returns the (possibly new) head.
OsHeapCell *DLExtract(OsHeapCell *list, OsHeapCell *cell) {
    if (cell->next != NULL) {
        cell->next->prev = cell->prev;
    }
    if (cell->prev == NULL) {
        list = cell->next;
    } else {
        cell->prev->next = cell->next;
    }
    return list;
}

// Inserts cell into the address-sorted list, merging it with neighbours it touches. Returns the head.
OsHeapCell *DLInsert(OsHeapCell *list, OsHeapCell *cell) {
    OsHeapCell *prev = NULL;
    OsHeapCell *next = list;

    for (; next != NULL; prev = next, next = next->next) {
        if (cell <= next) {
            break;
        }
    }
    cell->next = next;
    cell->prev = prev;
    if (next != NULL) {
        next->prev = cell;
        if ((u8 *)cell + cell->size == (u8 *)next) {
            cell->size += next->size;
            next = next->next;
            cell->next = next;
            if (next != NULL) {
                next->prev = cell;
            }
        }
    }
    if (prev != NULL) {
        prev->next = cell;
        if ((u8 *)prev + prev->size == (u8 *)cell) {
            prev->size += cell->size;
            prev->next = next;
            if (next != NULL) {
                next->prev = prev;
            }
        }
        return list;
    }
    return cell;
}

// First-fit allocation from heap (negative = the current heap) of arena id; the block gets a 0x20-byte header.
void *OS_AllocFromHeap(s32 id, s32 heap, u32 size) {
    OsHeapInfo *info;
    OsHeapDesc *desc;
    OsHeapCell *cell;
    OsHeapCell *rest;
    u32 state;
    u32 leftover;

    state = OS_DisableInterrupts();
    info = OSiHeapInfo[id];
    if (info == NULL) {
        OS_RestoreInterrupts(state);
        return NULL;
    }
    if (heap < 0) {
        heap = info->currentHeap;
    }
    desc = &info->heaps[heap];
    size = (size + 0x3f) & ~0x1f;
    for (cell = desc->free; cell != NULL; cell = cell->next) {
        if ((s32)size <= cell->size) {
            break;
        }
    }
    if (cell == NULL) {
        OS_RestoreInterrupts(state);
        return NULL;
    }
    leftover = cell->size - size;
    if (leftover < 0x40) {
        desc->free = DLExtract(desc->free, cell);
    } else {
        cell->size = size;
        rest = (OsHeapCell *)((u8 *)cell + size);
        rest->size = leftover;
        rest->prev = cell->prev;
        rest->next = cell->next;
        if (rest->next != NULL) {
            rest->next->prev = rest;
        }
        if (rest->prev != NULL) {
            rest->prev->next = rest;
        } else {
            desc->free = rest;
        }
    }
    desc->allocated = DLAddFront(desc->allocated, cell);
    OS_RestoreInterrupts(state);
    return (u8 *)cell + 0x20;
}

// Returns a block from OS_AllocFromHeap to the free list of its heap.
void OS_FreeToHeap(s32 id, s32 heap, void *ptr) {
    OsHeapInfo *info;
    OsHeapDesc *desc;
    OsHeapCell *cell;
    u32 state;

    state = OS_DisableInterrupts();
    info = OSiHeapInfo[id];
    if (heap < 0) {
        heap = info->currentHeap;
    }
    desc = &info->heaps[heap];
    cell = (OsHeapCell *)((u8 *)ptr - 0x20);
    desc->allocated = DLExtract(desc->allocated, cell);
    desc->free = DLInsert(desc->free, cell);
    OS_RestoreInterrupts(state);
}

// Returns TRUE if address is in the extended main memory (0x0d000000 to 0x0e000000).
BOOL OS_IsOnExtendedMainMemory(const void *address) {
    if ((u32)address >= 0x0d000000) {
        if ((u32)address < 0x0e000000) {
            return TRUE;
        }
    }
    return FALSE;
}

// Returns TRUE if address is in palette, VRAM or OAM space (0x05000000 to 0x07000800).
BOOL OS_IsOnVram(const void *address) {
    if ((u32)address >= 0x05000000) {
        if ((u32)address < 0x07000800) {
            return TRUE;
        }
    }
    return FALSE;
}
