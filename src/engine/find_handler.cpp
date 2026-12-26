#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/record_cursor.h"

// Exception_FindHandler (0x0200c17c, provisional name): walks the action records of the frame looking for one that handles the thrown type (a
// catch block that matches, or an exception specification that does not permit it) and returns it.
const u8 *Exception_FindHandler(RecordCursor *self, RangeLookup *lookup, u32 *out) {
    RecordLookupContext context;
    CatchBlockRecord catchBlock;
    WordTable specification;
    const u8 *next;

    context.lookup = *lookup;
    context.cursor = *self;
    u32 kind = Info_GetKind5(&context.lookup);
    for (;;) {
        switch (kind) {
        case 12:
            catchBlock.catchType = context.lookup.item[1] | (context.lookup.item[2] << 8) |
                                   (context.lookup.item[3] << 16) | (context.lookup.item[4] << 24);
            next = ReadPackedU32(context.lookup.item + 5, &catchBlock.pcOffset);
            ReadPackedS32(next, &catchBlock.cinfoRef);
            if (!Exception_CompareType(*(void **)self, catchBlock.catchType, out)) {
                break;
            }
            goto done;
        case 15:
            next = ReadPackedU32(context.lookup.item + 1, &specification.count);
            next = ReadPackedU32(next, &specification.pcOffset);
            specification.data = (u8 *)ReadPackedS32(next, &specification.cinfoRef);
            if (WordTable_Scan(*(void **)self, &specification) == 0) {
                Exception_HandleUnexpected(self, lookup, &specification, context.lookup.item);
            }
            break;
        case 1:
        case 14:
        default:
            CallHook_0200c55c();
            goto done;
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 13:
        case 16:
        case 17:
        case 18:
        case 19:
            break;
        }
        kind = RangeLookup_Step(&context);
    }
done:
    return context.lookup.item;
}
