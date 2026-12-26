#include "sdk/mi/mi_cache.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/os/os_interrupts.h"

// MI_ReadCache(cache, buffer, offset, length) (0x02016900): handles up to 32 blocks per pass; blocks found on the used
// list are moved to its front and copied, the others are queued
BOOL MI_ReadCache(MiCache *cache, void *buffer, u32 offset, u32 length) {
    BOOL ret = TRUE;
    u32 shift = cache->shift;
    const u32 unit = 1 << shift;
    u32 page = offset >> shift;
    u32 end = offset + length + (1 << shift) - 1;
    u32 n;

    while ((n = ((end >> shift) - page > 32) ? 32 : (end >> shift) - page) != 0) {
        u32 bits = (1 << n) - 1;
        u32 bak = OS_DisableInterrupts();
        MiCacheBlock **pp;

        for (pp = &cache->used; *pp != NULL && bits != 0; pp = &(*pp)->next) {
            MiCacheBlock *p = *pp;
            u32 index = p->index - page;

            if (index < n && (bits & (1 << index)) != 0) {
                *pp = p->next;
                p->next = cache->used;
                cache->used = p;
                pp = &cache->used;
                if (buffer != NULL) {
                    int skip = 0;
                    int src = (p->index << cache->shift) - offset;
                    u32 len = unit;

                    if (src < 0) {
                        len += src;
                        skip -= src;
                        src = 0;
                    }
                    if (src + len > length) {
                        len = length - src;
                    }
                    MI_CpuCopy(p->buffer + skip, (u8 *)buffer + src, len);
                }
                bits &= ~(1 << index);
            }
        }
        OS_RestoreInterrupts(bak);
        if (bits != 0) {
            ret = FALSE;
            MIi_QueueCacheBlocks(cache, page, bits);
        }
        page += n;
    }
    return ret;
}
