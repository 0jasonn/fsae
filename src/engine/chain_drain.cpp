#include "engine/functions.h"
#include "engine/chain.h"
#include "global.h"
#include "types.h"

// Chain_Drain() (0x0200c500): takes the entries off the chain at __global_destructor_chain one by one, unlinking each before its
// callback is called with (arg, -1).
void Chain_Drain(void) {
    ChainNode *node;
    void (*callback)(void *, s32);

    node = __global_destructor_chain;
    while (node != NULL) {
        __global_destructor_chain = node->next;
        callback = (void (*)(void *, s32))node->callback;
        callback((void *)node->arg, -1);
        node = __global_destructor_chain;
    }
}
