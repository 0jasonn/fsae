#include "engine/functions.h"
#include "game/zmem.h"
#include "global.h"
#include "engine/vblank.h"

// zMalloc (0x0202a39c): first-fit allocator over the block table at zmemHeap (u16 entry count, then {u16 start,
// u16 end} records, offsets from the table base). It tries the block ending at the heap top bgScreenPages first and
// otherwise places the block just below an existing one; the new block is cleared. Returns NULL if nothing fits.

void *zMalloc(u16 size) {
    u8 *top = bgScreenPages;
    u8 *bs;
    u16 *table = (u16 *)zmemHeap;
    u16 i;
    u8 *base = zmemHeap;
    u8 *cand;
    u16 k;
    int fits = 1;
    u16 count = table[0];
    u8 *be;
    u8 *limit;
    u8 *bstart;
    u16 j;
    size = (u16)((size + 3) & 0xfffc);
    cand = top - size;

    {
        for (i = 0; i < count; i++) {
            bs = base + table[i * 2 + 1];
            be = base + table[i * 2 + 2];
            if (bs <= cand && cand <= be) {
                fits = 0;
                break;
            }
            if (bs <= top && top <= be) {
                fits = 0;
                break;
            }
            if (bs <= cand && top <= be) {
                fits = 0;
                break;
            }
            if (cand <= bs && be <= top) {
                fits = 0;
                break;
            }
        }
    }

    if (!fits) {
        limit = (u8 *)(table + 3 + count * 2);
        k = 0;
        do {
            bstart = zmemHeap + table[k * 2 + 1];
            cand = bstart - size;
            fits = 0;
            if (cand < limit) {
                continue;
            }
            fits = 1;
            for (j = 0; j < count; j++) {
                bs = zmemHeap + table[j * 2 + 1];
                be = zmemHeap + table[j * 2 + 2];
                if (bs <= cand && cand < be) {
                    fits = 0;
                    break;
                }
                if (bs < bstart && bstart <= be) {
                    fits = 0;
                    break;
                }
                if (bs <= cand && bstart <= be) {
                    fits = 0;
                    break;
                }
                if (cand <= bs && be <= bstart) {
                    fits = 0;
                    break;
                }
            }
            if (fits) {
                break;
            }
        } while (k++, k < count);
    }

    if (!fits) {
        return 0;
    }
    ((u16 *)zmemHeap)[count * 2 + 1] = (u16)(cand - zmemHeap);
    ((u16 *)zmemHeap)[count * 2 + 2] = (u16)(cand - zmemHeap + size);
    ((u16 *)zmemHeap)[0] = count + 1;
    MemClearFast(cand, size);
    return cand;
}
