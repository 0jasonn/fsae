#include "engine/functions.h"
#include "engine/chain.h"
#include "global.h"
#include "types.h"

// Chain_Push(a, b, node) (0x0200c574): links node in front of the chain at __global_destructor_chain. The first argument goes to
// the arg word and the second to the callback word of the node.
void Chain_Push(u32 a, u32 b, ChainNode *node) {
    node->next = __global_destructor_chain;
    node->callback = b;
    node->arg = a;
    __global_destructor_chain = node;
}
