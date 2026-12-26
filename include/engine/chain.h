#ifndef ENGINE_CHAIN_H
#define ENGINE_CHAIN_H

#include "global.h"
#include "types.h"

// Entry of the global chain whose head is __global_destructor_chain: next entry, a callback and the argument it is called with.
typedef struct ChainNode {
    struct ChainNode *next;
    u32 callback;
    u32 arg;
} ChainNode;

extern ChainNode *__global_destructor_chain;

extern "C" void __register_global_object(void *object, void *destructor, void *node); // node is a ChainNode
extern "C" void __destroy_global_chain(void);

#endif
