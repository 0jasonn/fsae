#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/record_cursor.h"

// RangeLookup_Step(lookup) (func_0200b458): moves the lookup on to its next packed item and returns the item's kind
// (low five bits of its first byte). An item with bit 7 set, or no item, resolves the lookup again first. A kind 1
// item is a skip: the next item is the current one plus the value it holds, repeated while the kind stays 1.
u32 RangeLookup_Step(RecordLookupContext *self) {
    RangeLookup *lookup = &self->lookup;
    u32 v[39];
    const u8 *item;
    const u8 *p;
    u32 key;
    u8 kind;

    for (;;) {
        item = lookup->item;
        if (item == NULL || (item[0] & 0x80)) {
            key = Slot_RestoreFromStack(&self->cursor, lookup);
            RangeLookup_Resolve(key, lookup);
            if (lookup->data == NULL) {
                return 0xff;
            }
            PackedRec_Parse(&self->cursor, lookup);
            if (lookup->item == NULL) {
                continue;
            }
        } else {
            kind = item[0] & 0x1f;
            switch (kind) {
            case 2:
                p = ReadPackedS32(item + 1, &v[38]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 3:
                p = ReadPackedS32(item + 1, &v[36]);
                p = ReadPackedS32(p, &v[37]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 4:
                p = ReadPackedS32(item + 1, &v[35]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 5:
                p = ReadPackedS32(item + 1, &v[32]);
                p = ReadPackedU32(p, &v[33]);
                p = ReadPackedU32(p, &v[34]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 6:
                p = ReadPackedS32(item + 1, &v[30]);
                p = ReadPackedS32(p, &v[31]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 7:
                p = ReadPackedS32(item + 1, &v[28]);
                p = ReadPackedS32(p, &v[29]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 8:
                p = ReadPackedS32(item + 1, &v[25]);
                p = ReadPackedS32(p, &v[26]);
                p = ReadPackedS32(p, &v[27]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 9:
                p = ReadPackedS32(item + 1, &v[21]);
                p = ReadPackedS32(p, &v[22]);
                p = ReadPackedU32(p, &v[23]);
                p = ReadPackedU32(p, &v[24]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 10:
                p = ReadPackedS32(item + 1, &v[20]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 11:
                p = ReadPackedS32(item + 1, &v[18]);
                p = ReadPackedS32(p, &v[19]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 12:
                p = ReadPackedU32(item + 5, &v[16]);
                lookup->item = (u8 *)ReadPackedS32(p, &v[17]);
                break;
            case 13:
                lookup->item = (u8 *)ReadPackedS32(item + 1, &v[15]);
                break;
            case 15:
                p = ReadPackedU32(item + 1, &v[12]);
                p = ReadPackedU32(p, &v[13]);
                p = ReadPackedS32(p, &v[14]);
                lookup->item = (u8 *)(p + v[12] * 4);
                break;
            case 16:
                p = ReadPackedS32(item + 1, &v[9]);
                p = ReadPackedS32(p, &v[10]);
                p = ReadPackedS32(p + 4, &v[11]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 17:
                p = ReadPackedS32(item + 1, &v[5]);
                p = ReadPackedS32(p, &v[7]);
                p = ReadPackedS32(p + 1, &v[6]);
                p = ReadPackedS32(p, &v[8]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 18:
                p = ReadPackedS32(item + 1, &v[2]);
                p = ReadPackedS32(p + 1, &v[3]);
                p = ReadPackedU32(p, &v[4]);
                lookup->item = (u8 *)(p + 4);
                break;
            case 19:
                lookup->item = (u8 *)ReadPackedS32(item + 1, &v[1]);
                break;
            default:
                return 0xff;
            }
        }
        break;
    }

    kind = lookup->item[0] & 0x1f;
    if (kind != 1) {
        return kind;
    }
    do {
        ReadPackedS32(lookup->item + 1, &v[0]);
        lookup->item += v[0];
        kind = lookup->item[0] & 0x1f;
    } while (kind == 1);
    return kind;
}
