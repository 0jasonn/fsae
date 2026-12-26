#include "global.h"
#include "types.h"
#include "engine/range_lookup.h"
#include "engine/record_cursor.h"

// RecordCursor_FindActiveCatch (0x0200bf48): loads the record of the cursor. Works on copies of the lookup and the cursor, steps
// through the lookup until kind 13 gives the record offset, and returns the record address (0 for the other ends).
// The name RecordCursor_FindActiveCatch is provisional.
u32 RecordCursor_FindActiveCatch(RecordCursor *self, RangeLookup *lookup) {
    u32 offset;
    RecordLookupContext context;
    u32 kind;
    u8 *record;

    context.lookup = *lookup;
    context.cursor = *self;
    kind = Info_GetKind5(&context);
    for (;;) {
        switch (kind) {
        case 1:
        case 14:
        default:
            return 0;
        case 0: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        case 15: case 16: case 17: case 18:
            kind = RangeLookup_Step(&context);
            break;
        case 13:
            ReadPackedS32(context.lookup.item + 1, &offset);
            {
                u8 *base = (u8 *)context.cursor.base;
                u32 off = offset;
                record = base + off;
                self->cached = *(u32 *)(record + 4);
                self->object = *(u32 *)(base + off);
            }
            self->destructor = 0;
            self->result = (u32)record;
            return (u32)record;
        }
    }
}
