#include "engine/functions.h"
#include "engine/node.h"
#include "engine/record_cursor.h"
#include "global.h"
#include "types.h"

#pragma exceptions on

// Exception_HandleUnexpected (0x0200c11c, provisional name): the thrown type is not in the exception specification of a
// frame. Unwinds up to that frame, fills the specification's catch record with the exception (object, type name,
// destructor and the action record of the specification) and goes on at the specification's handler, which calls
// unexpected().
void Exception_HandleUnexpected(RecordCursor *context, RangeLookup *lookup, WordTable *specification, const u8 *action) {
    NodeRec *catchRecord;

// Compiler pragma for the exception runtime: an exception that leaves a destructor during the unwinding ends the program
// (record kind 14 in Exception_FindHandler). Inferred from the code order; the ROM's exception table is empty.
#pragma exception_terminate
    Exception_UnwindStack(context, lookup, action);
    catchRecord = (NodeRec *)(context->base + specification->cinfoRef);
    catchRecord->w0 = context->object;
    catchRecord->text = (u8 *)context->cached;
    catchRecord->w8 = context->destructor;
    catchRecord->w14 = (u32)action;
    Ctx_RestoreRegsJump(context, (u32)lookup, (void (*)(void))(lookup->base + specification->pcOffset));
}
