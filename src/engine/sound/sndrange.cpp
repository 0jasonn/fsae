#include "engine/functions.h"
#include "engine/sound/sndheap_exp.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndlink.h"

// Range tree of the sound heaps: a node is the head of a heap (ExpHeap) with the list of the heaps inside its range. The
// root list is sndHeapRootList, its flag word sndHeapRootListInitialized says whether the root has been initialised.
extern "C" {
extern SndList sndHeapRootList;
extern u32 sndHeapRootListInitialized;
}

// HeapList_FindContaining: returns the deepest node whose range contains value (searching the children of each matching node),
// or 0 when no node in the list contains it.
extern "C" u8 *HeapList_FindContaining(SndList *list, u32 value);
u8 *HeapList_FindContaining(SndList *list, u32 value) {
    u8 *node;
    u8 *found;

    node = NNS_FndGetNextListObject(list, 0);
    if (node != 0) {
        do {
            if ((u32)((ExpHeap *)node)->start <= value && value < (u32)((ExpHeap *)node)->end) {
                found = HeapList_FindContaining(&((ExpHeap *)node)->childList, value);
                if (found == 0) {
                    found = node;
                }
                return found;
            }
            node = NNS_FndGetNextListObject(list, node);
        } while (node != 0);
    }
    return 0;
}

// HeapList_FindParentList: the child list of the node that contains the address of node (or the root list).
extern "C" SndList *HeapList_FindParentList(u8 *node);
SndList *HeapList_FindParentList(u8 *node) {
    u8 *found;
    SndList *parent;

    found = HeapList_FindContaining(&sndHeapRootList, (u32)node);
    parent = &sndHeapRootList;
    if (found != 0) {
        parent = &((ExpHeap *)found)->childList;
    }
    return parent;
}

// NNSi_FndInitHeapHead (0x020c2120, provisional name): sets up the head common to every heap kind (tag, range [start, end), flags), initialises its child
// list and links it into the range tree.
#pragma opt_propagation off
void NNSi_FndInitHeapHead(void *obj, u32 tag, void *start, void *end, u16 flag) {
    ExpHeap *node = (ExpHeap *)obj;
    u32 bits;

    bits = 0;
    bits = bits & ~0xff;
    bits = bits | (flag & 0xff);
    node->signature = tag;
    node->start = (u8 *)start;
    node->end = (u8 *)end;
    node->attribute = bits;
    NNS_FndInitList(&node->childList, 4);
    if (sndHeapRootListInitialized == 0) {
        NNS_FndInitList(&sndHeapRootList, 4);
        sndHeapRootListInitialized = 1;
    }
    NNS_FndAppendListObject(HeapList_FindParentList((u8 *)node), (u8 *)node);
}
#pragma opt_propagation reset
