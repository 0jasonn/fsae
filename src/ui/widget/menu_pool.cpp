#include "engine/functions.h"
#include "engine/sound/sndarchive_api.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndslot.h"
#include "engine/heap_vcall.h"
#include "engine/sound/sndstate_startlist.h"
#include "engine/menu_init.h"
#include "ui/widget/menu_release.h"

// The sound handle pool of the manual viewer (MenuPool, ui/widget/menu_pool.h), followed by the entry points that
// create, run and release the viewer.

// Clears two words.
void Menu_ClearPair(u32 *pair) {
    pair[0] = 0;
    pair[1] = 0;
}

// Empty hook (no work).
void Menu_NoOp2(void) {
}

extern "C" {
s32 NNS_SndArcGetSeqArcSeqCount(s32 value);
s32 NNS_SndArcGetSeqCount(void);
void NNS_SndInit(void *obj);
void NNS_SndHandleInit(void *obj);
void NNS_SndMain(void);
}

// Menu_InitPool (0x020bec80): sets up the pool object: the entries (id -1), the extra object at +0x234, the counts
// and the ready flag.
void Menu_InitPool(MenuPool *pool, s32 value) {
    u32 i;

    NNS_SndInit(pool);
    NNS_SndArcInitOnMemory((SndArchive *)&pool->archive, (void *)value);
    NNS_SndArcPlayerSetup(0);
    for (i = 0; i < 16; i++) {
        NNS_SndHandleInit(&pool->entries[i]);
        pool->entries[i].id = -1;
        pool->entries[i].unk_08 = 0;
        pool->entries[i].unk_0c = 0;
    }
    NNS_SndHandleInit(&pool->unk_234);
    *(s32 *)((u8 *)pool + 0x238) = -1;
    *(s32 *)((u8 *)pool + 0x23c) = 0;
    pool->current = 0;
    pool->count = NNS_SndArcGetSeqArcSeqCount(0);
    pool->unk_0c = NNS_SndArcGetSeqCount();
    pool->ready = 1;
}

// Once per frame: stops the sequence of every entry that is marked to stop and was not refreshed since the last frame,
// then runs the sound library.
extern "C" void Menu_UpdatePool(void *obj) {
 MenuPool *pool=(MenuPool *)obj;
 if (!pool->ready) return;
 for (u32 i=0; i<16; ++i) {
   if (pool->entries[i].handle) {
     if (pool->entries[i].unk_0c==0) {
       if (pool->entries[i].unk_08) {
         NNS_SndPlayerStopSeq(&pool->entries[i],0);
         pool->entries[i].id=-1;
         pool->entries[i].unk_08=0;
       }
     } else pool->entries[i].unk_0c=0;
   }
 }
 NNS_SndMain();
}

s32 Menu_InRange(void *self, s32 value, s32 low, s32 high);
s32 Menu_ClampValue(void *self, s32 value, s32 low, s32 high);
extern "C" MenuPoolEntry *Menu_FindPoolEntry(MenuPool *pool, s32 id);

// Starts sound id of sequence archive 0 on the pool entry of that id (or on a new one), with its pan from value unless
// value is 0x80. Returns the entry, or 0 when the pool is not ready or id is out of range.
void *Menu_AcquirePoolEntry(void *poolObj, s32 id, s32 value) {
    MenuPool *pool = (MenuPool *)poolObj;
    MenuPoolEntry *entry;
    s32 level;

    if (pool->ready == 0) {
        return 0;
    }
    if (Menu_InRange(pool, id, 0, pool->count) == 0) {
        return 0;
    }
    entry = Menu_FindPoolEntry(pool, id);
    if (entry == 0) {
        entry = Menu_AllocPoolEntry(pool, 1);
    }
    if (entry == 0) {
        return 0;
    }
    NNS_SndPlayerStopSeq(entry, 0);
    NNS_SndArcPlayerStartSeqArc(entry, 0, id);
    if (value != 0x80) {
        level = Menu_ClampValue(pool, value, 0, 0xff);
        NNS_SndPlayerSetTrackPan((void * volatile *)entry, 0xffff, level - 0x80);
    }
    entry->id = id;
    entry->unk_08 = 0;
    return entry;
}

// Menu_FindPoolEntry (0x020bee6c): finds the entry in use with the id (the id must be in range 0..count, see
// Menu_InRange). Returns 0 when there is none.
MenuPoolEntry *Menu_FindPoolEntry(MenuPool *pool, s32 id) {
    u32 i;
    s32 offset;
    u8 *entry;

    if (Menu_InRange(pool, id, 0, pool->count) == 0) {
        return 0;
    }
    for (i = 0; i < 16; i++) {
        offset = i * 0x18;
        entry = (u8 *)pool + offset;
        if (id == *(s32 *)(entry + 0xb8)) {
            if (*(s32 *)(entry + 0xb4) != 0) {
                return (MenuPoolEntry *)((u8 *)pool + 0xb4 + offset);
            }
        }
    }
    return 0;
}

s32 Menu_WrapInto(void *self, s32 value, s32 a, s32 b);

// Menu_AllocPoolEntry (0x020beed4): moves the current index of the pool on by one (wrapped into 0..15) and looks for an
// entry that is not in use, starting there. The first free entry becomes current and is returned. When none is free and
// flag is set, the entry at the current index is returned (otherwise 0).
MenuPoolEntry *Menu_AllocPoolEntry(MenuPool *pool, s32 flag) {
    u32 i;
    s32 zero;
    s32 index;
    MenuPoolEntry *entry;

    i = 0;
    pool->current = Menu_WrapInto(pool, pool->current + 1, i, 0x10);
    zero = 0;
    for (i = 0; i < 16; i++) {
        index = Menu_WrapInto(pool, pool->current + i, zero, 0x10);
        if (pool->entries[index].handle == 0) {
            pool->current = index;
            return &pool->entries[index];
        }
    }
    entry = 0;
    if (flag != 0) {
        entry = &pool->entries[pool->current];
    }
    return entry;
}

// Wraps the value into the range between a and b (the lower end is the smaller of the two): a value below the lower
// end gains the range, a value at or above the upper end loses it. The first argument is the caller object (unused).
s32 Menu_WrapInto(void *self, s32 value, s32 a, s32 b) {
    s32 range;
    s32 swap;

    range = b - a;
    if (range < 0) {
        swap = a;
        a = b;
        b = swap;
        range = swap - a;
    }
    if (value < a) {
        value += range;
    } else if (value >= b) {
        value -= range;
    }
    return value;
}

// Clamps the value into [low, high].
s32 Menu_ClampValue(void *self, s32 value, s32 low, s32 high) {
    if (value < low) {
        value = low;
    } else if (value > high) {
        value = high;
    }
    return value;
}

// Nonzero when low <= value < high.
s32 Menu_InRange(void *self, s32 value, s32 low, s32 high) {
    if (value >= low && value < high) {
        return 1;
    }
    return 0;
}

// Menu_CreateEntryDefault (0x020befd0): Menu_CreateEntryEx with a zero sixth argument.
void Menu_CreateEntryDefault(void *out, void *checker, void *a, void *b, void *c) {
    Menu_CreateEntryEx(out, checker, a, b, c, 0);
}

// Menu_CreateEntryEx (0x020beff4): looks up the object for id 0x40628 in the checker (NNS_FndAllocFromAllocator), makes it with
// Menu_InitState when the lookup found something, then creates the entry with RectBufSet_init and stores it in *out.
void Menu_CreateEntryEx(void *out, void *checker, void *a, void *b, void *c, u16 d) {
    MenuWork *menu;

    menu = (MenuWork *)NNS_FndAllocFromAllocator(checker, 0x40628);
    if (menu != 0) {
        menu = (MenuWork *)Menu_InitState((u8 *)menu);
    }
    RectBufSet_init(menu, checker, a, b, (s32)c, d);
    *(MenuWork **)out = menu;
}

// Runs the menu main sequence for the menu held by the wrapper.
void Menu_RunFromWrapper(MenuWrapper *w) {
    Menu_Run(w->ptr);
}

// Menu_ReleaseWrapper (0x020bf06c): releases the menu held by the wrapper (Menu_releaseBlocks), notifies NNS_FndFreeToAllocator and
// clears the wrapper pointer. Called by Knife_ForwardMenuWrapper.
extern "C" void Menu_ReleaseWrapper(MenuWrapper *wrapper, void *arg);
void Menu_ReleaseWrapper(MenuWrapper *wrapper, void *arg) {
    MenuWork *menu;

    menu = wrapper->ptr;
    Menu_releaseBlocks(menu);
    NNS_FndFreeToAllocator(arg, menu);
    wrapper->ptr = 0;
}
