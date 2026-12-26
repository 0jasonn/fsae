#ifndef ENGINE_RECORD_CURSOR_H
#define ENGINE_RECORD_CURSOR_H

#include "types.h"
#include "engine/range_lookup.h"

// Packed-record cursor and saved register state used by the record interpreter.
typedef struct RecordCursor {
    u32 cached;        // 0x00: nonzero when the record is already loaded
    u32 object;
    u32 destructor;
    u32 result;        // 0x0c: value returned by the table lookup, 0 when none
    u32 key;           // 0x10: key for the range table
    u32 top;           // 0x14: saved stack top
    u32 base;          // 0x18: current record's base address
    union {
        u32 words[21];     // 0x1c: the block below copied as one
        struct {
            u32 slots[16];     // 0x1c: saved registers; slots 7 and 11 also hold alternate bases
            u8 unk_5c[4];
            u32 value1;        // 0x60: packed stack offset
            u32 value2;        // 0x64: optional packed value
            u16 mask;          // 0x68: register restoration mask
            u8 flag6a;
            u8 flag6b;
            u8 flag6c;
        };
    };
} RecordCursor;

// State of an action lookup in progress: the range found and a copy of the throw context.
typedef struct RecordLookupContext {
    RangeLookup lookup;
    RecordCursor cursor;
} RecordLookupContext;

// Decoded exception specification record: the permitted types (count entries at data) of a throw() list.
typedef struct WordTable {
    u32 count;
    u32 pcOffset;
    u32 cinfoRef;
    u8 *data;
} WordTable;

// Decoded catch block record.
typedef struct CatchBlockRecord {
    u32 catchType;
    u32 pcOffset;
    u32 cinfoRef;
} CatchBlockRecord;

#ifdef __cplusplus
extern "C" {
#endif
void RecordCursor_Fetch(RecordCursor *self);
void PackedRec_Parse(RecordCursor *self, RangeLookup *src);
u32 Slot_RestoreFromStack(RecordCursor *self, RangeLookup *lookup); // the second argument is not read
void Node_Write(void *self, u32 offset, u32 extra);
u32 RecordCursor_FindActiveCatch(RecordCursor *self, RangeLookup *lookup);
const u8 *Exception_FindHandler(RecordCursor *self, RangeLookup *lookup, u32 *out);
const u8 *ReadPackedS32(const u8 *src, u32 *out);
u8 Info_GetKind5(void *self);
u32 RangeLookup_Step(RecordLookupContext *self);
s32 WordTable_Scan(void *self, WordTable *table);
void Exception_HandleUnexpected(RecordCursor *context, RangeLookup *lookup, WordTable *table, const u8 *src);
void Exception_UnwindStack(RecordCursor *self, RangeLookup *lookup, const u8 *src);
#ifdef __cplusplus
}
#endif

void CallHook_0200c55c(void);
void Ctx_RestoreRegsJump(void *context, unsigned long unused, void (*target)(void));

#endif
