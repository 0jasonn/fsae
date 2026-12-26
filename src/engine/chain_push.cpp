#include "engine/functions.h"
#include "engine/chain.h"
#include "global.h"
#include "types.h"

// __register_global_object(object, destructor, node) (0x0200c574, C++ runtime): links node in front of the
// chain at __global_destructor_chain, with the object and its destructor.
void __register_global_object(void *object, void *destructor, void *nodePtr) {
    ChainNode *node = (ChainNode *)nodePtr;

    node->next = __global_destructor_chain;
    node->callback = (u32)destructor;
    node->arg = (u32)object;
    __global_destructor_chain = node;
}
