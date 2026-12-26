#include "engine/functions.h"
#include "engine/sound/sndheap_exp.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndlink.h"

// Range tree (provisional). A node has its key at +0, a child list at +0xc (the child list shares its words with the
// bounds, so the bounds are read by offset), the range [lo, hi) at +0x18 and +0x1c and a flags word at +0x20. The root
// list is sndHeapRootList, its flag word sndHeapRootListInitialized says whether the root has been initialised.
extern "C" {
extern SndList sndHeapRootList;
extern u32 sndHeapRootListInitialized;
}

// SndRangeTree_Find: returns the deepest node whose range contains value (searching the children of each matching node),
// or 0 when no node in the list contains it.
extern "C" u8 *SndRangeTree_Find(SndList *list, u32 value);
u8 *SndRangeTree_Find(SndList *list, u32 value) {
    u8 *node;
    u8 *found;

    node = LinkList_Next(list, 0);
    if (node != 0) {
        do {
            if (*(u32 *)(node + 0x18) <= value && value < *(u32 *)(node + 0x1c)) {
                found = SndRangeTree_Find((SndList *)(node + 0xc), value);
                if (found == 0) {
                    found = node;
                }
                return found;
            }
            node = LinkList_Next(list, node);
        } while (node != 0);
    }
    return 0;
}

// SndRangeTree_ParentList: the child list of the node that contains the address of node (or the root list).
extern "C" SndList *SndRangeTree_ParentList(u8 *node);
SndList *SndRangeTree_ParentList(u8 *node) {
    u8 *found;
    SndList *parent;

    found = SndRangeTree_Find(&sndHeapRootList, (u32)node);
    parent = &sndHeapRootList;
    if (found != 0) {
        parent = (SndList *)(found + 0xc);
    }
    return parent;
}

// SndHeap_InitHead (0x020c2120, provisional name): sets up the head common to every heap kind (tag, range [start, end), flags), initialises its child
// list and links it into the range tree.
#pragma opt_propagation off
void SndHeap_InitHead(void *obj, u32 tag, void *start, void *end, u16 flag) {
    u8 *node = (u8 *)obj;
    u32 bits;

    bits = 0;
    bits = bits & ~0xff;
    bits = bits | (flag & 0xff);
    *(u32 *)(node + 0x0) = tag;
    *(u32 *)(node + 0x18) = (u32)start;
    *(u32 *)(node + 0x1c) = (u32)end;
    *(u32 *)(node + 0x20) = bits;
    SndList_Init((SndList *)(node + 0xc), 4);
    if (sndHeapRootListInitialized == 0) {
        SndList_Init(&sndHeapRootList, 4);
        sndHeapRootListInitialized = 1;
    }
    SndList_Append(SndRangeTree_ParentList(node), node);
}
#pragma opt_propagation reset
