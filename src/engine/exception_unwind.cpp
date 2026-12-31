#include "engine/functions.h"
#include "engine/record_cursor.h"
#include "global.h"
#include "sdk/runtime/runtime_math.h"
#include "types.h"

#pragma exceptions on
// The ROM keeps values that are used once (the register flags, the end of a record) in registers across the calls,
// which mwcc does only with propagation off. Probably a setting of the original unit: the other functions of the
// unwinder (0x0200b1c8 to 0x0200c4a8) come out the same with and without it.
#pragma opt_propagation off

typedef void (*UnwindDestructor)(u32 object, s32 mode);
typedef void (*UnwindDelete)(u32 object);

// Reads a little-endian word at p into *out and returns the next byte.
static inline const u8 *ReadRecordWord(const u8 *p, u32 *out) {
    *out = p[0] | p[1] << 8 | p[2] << 16 | p[3] << 24;
    return p + 4;
}

// Kind 1: goes on at the record offset bytes away.
static inline void Unwind_Branch(RangeLookup *lookup) {
    u32 offset;

    ReadPackedS32(lookup->item + 1, &offset);
    lookup->item += offset;
}

// Kind 2: destroys a local object.
static inline void Unwind_DestroyLocal(RecordCursor *context, RangeLookup *lookup) {
    u32 local;
    u32 destructor;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &local);
    object = context->base + local;
    ReadRecordWord(next, &destructor);
    ((UnwindDestructor)destructor)(object, -1);
    lookup->item = (u8 *)(next + 4);
}

// Kind 3: destroys a local object when its condition byte (in a register with flag 0x40) is set.
static inline void Unwind_DestroyLocalCond(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 condition;
    u32 local;
    u32 destructor;
    u32 inRegister = action & 0x40;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &condition);
    next = ReadPackedS32(next, &local);
    next = ReadRecordWord(next, &destructor);
    if (inRegister ? (context->slots[condition] & 0xff) : *(u8 *)(context->base + condition)) {
        ((UnwindDestructor)destructor)(context->base + local, -1);
    }
    lookup->item = (u8 *)next;
}

// Kind 4: destroys the object a local pointer (in a register with flag 0x20) points at.
static inline void Unwind_DestroyLocalPointer(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 destructor;
    u32 inRegister = action & 0x20;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadRecordWord(next, &destructor);
    ((UnwindDestructor)destructor)(inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer), -1);
    lookup->item = (u8 *)next;
}

// Kind 5: destroys the elements of a local array, last one first.
static inline void Unwind_DestroyLocalArray(RecordCursor *context, RangeLookup *lookup) {
    u32 local;
    u32 count;
    u32 size;
    u32 i;
    u32 destructor;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &local);
    next = ReadPackedU32(next, &count);
    next = ReadPackedU32(next, &size);
    next = ReadRecordWord(next, &destructor);
    object = context->base + local + count * size;
    for (i = count; i != 0; i--) {
        object -= size;
        ((UnwindDestructor)destructor)(object, -1);
    }
    lookup->item = (u8 *)next;
}

// Kind 6: destroys a base class of the object pointer points at (mode 0).
static inline void Unwind_DestroyBase(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 offset;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadPackedS32(next, &offset);
    next = ReadRecordWord(next, &destructor);
    object = inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer);
    ((UnwindDestructor)destructor)(object + offset, 0);
    lookup->item = (u8 *)next;
}

// Kind 7: destroys a member of the object pointer points at.
static inline void Unwind_DestroyMember(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 offset;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadPackedS32(next, &offset);
    next = ReadRecordWord(next, &destructor);
    object = inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer);
    ((UnwindDestructor)destructor)(object + offset, -1);
    lookup->item = (u8 *)next;
}

// Kind 8: destroys a member when the condition halfword (in a register with flag 0x40) is not 0.
static inline void Unwind_DestroyMemberCond(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 condition;
    u32 pointer;
    u32 offset;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &condition);
    next = ReadPackedS32(next, &pointer);
    next = ReadPackedS32(next, &offset);
    next = ReadRecordWord(next, &destructor);
    if ((action & 0x40) ? (s16)context->slots[condition] : *(s16 *)(context->base + condition)) {
        object = inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer);
        ((UnwindDestructor)destructor)(object + offset, -1);
    }
    lookup->item = (u8 *)next;
}

// Kind 9: destroys the elements of a member array, last one first.
static inline void Unwind_DestroyMemberArray(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 offset;
    u32 count;
    u32 size;
    u32 i;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadPackedS32(next, &offset);
    next = ReadPackedU32(next, &count);
    next = ReadPackedU32(next, &size);
    next = ReadRecordWord(next, &destructor);
    if (inRegister) {
        object = context->slots[pointer];
        object += offset;
    } else {
        object = *(u32 *)(context->base + pointer);
        object += offset;
    }
    object += count * size;
    for (i = count; i != 0; i--) {
        object -= size;
        ((UnwindDestructor)destructor)(object, -1);
    }
    lookup->item = (u8 *)next;
}

// Kind 10: calls the delete function for the block a local pointer points at (a new expression that did not finish).
static inline void Unwind_DeletePointer(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 deleteBlock;
    u32 inRegister = action & 0x20;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadRecordWord(next, &deleteBlock);
    ((UnwindDelete)deleteBlock)(inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer));
    lookup->item = (u8 *)next;
}

// Kind 11: the same when the condition byte (in a register with flag 0x40) is set.
static inline void Unwind_DeletePointerCond(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 condition;
    u32 pointer;
    u32 deleteBlock;
    u32 inRegister = action & 0x20;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &condition);
    next = ReadPackedS32(next, &pointer);
    next = ReadRecordWord(next, &deleteBlock);
    if ((action & 0x40) ? (context->slots[condition] & 0xff) : *(u8 *)(context->base + condition)) {
        ((UnwindDelete)deleteBlock)(inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer));
    }
    lookup->item = (u8 *)next;
}

// Kind 12: skips a catch block.
static inline void Unwind_SkipCatchBlock(RangeLookup *lookup) {
    u32 pcOffset;
    u32 cinfoRef;
    const u8 *next;

    next = ReadPackedU32(lookup->item + 5, &pcOffset);
    lookup->item = (u8 *)ReadPackedS32(next, &cinfoRef);
}

// Kind 13: leaves an active catch block. Its exception object is destroyed, or handed to the context when it is the one
// being thrown again.
static inline void Unwind_ActiveCatchBlock(RecordCursor *context, RangeLookup *lookup) {
    u32 cinfoRef;
    const u8 *next = ReadPackedS32(lookup->item + 1, &cinfoRef);
    u32 *catchInfo = (u32 *)(context->base + cinfoRef);

    if (catchInfo[2] != 0) {
        if (context->object == catchInfo[0]) {
            context->destructor = catchInfo[2];
        } else {
            ((UnwindDestructor)catchInfo[2])(catchInfo[0], -1);
        }
    }
    lookup->item = (u8 *)next;
}

// Kind 15: skips an exception specification.
static inline void Unwind_SkipSpecification(RangeLookup *lookup) {
    u32 count;
    u32 pcOffset;
    u32 cinfoRef;
    const u8 *next;

    next = ReadPackedU32(lookup->item + 1, &count);
    next = ReadPackedU32(next, &pcOffset);
    next = ReadPackedS32(next, &cinfoRef);
    lookup->item = (u8 *)(next + count * 4);
}

// Kind 16: destroys a base class whose destructor takes a table address (probably the VTT of a class with virtual
// bases) instead of the mode; the record holds the address and an offset.
static inline void Unwind_DestroyBaseVtt(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 offset;
    u32 vttOffset;
    u8 *vtt;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 object;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadPackedS32(next, &offset);
    next = ReadRecordWord(next, (u32 *)&vtt);
    next = ReadPackedS32(next, &vttOffset);
    next = ReadRecordWord(next, &destructor);
    object = inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer);
    ((UnwindDestructor)destructor)(object + offset, (s32)(vtt + vttOffset));
    lookup->item = (u8 *)next;
}

// Kind 17: the same with the address in a local, which has its own register flag (0x20 of the byte before it).
static inline void Unwind_DestroyBaseVttPointer(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 vttPointer;
    u32 offset;
    u32 vttOffset;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 vttInRegister;
    u32 object;
    u32 vtt;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    next = ReadPackedS32(next, &offset);
    vttInRegister = *next++ & 0x20;
    next = ReadPackedS32(next, &vttPointer);
    next = ReadPackedS32(next, &vttOffset);
    next = ReadRecordWord(next, &destructor);
    object = inRegister ? context->slots[pointer] : *(u32 *)(context->base + pointer);
    vtt = vttInRegister ? context->slots[vttPointer] : *(u32 *)(context->base + vttPointer);
    ((UnwindDestructor)destructor)(object + offset, vtt + vttOffset);
    lookup->item = (u8 *)next;
}

// Kind 18: destroys the elements of an array whose size in bytes is in a local, last one first.
static inline void Unwind_DestroyVariableArray(RecordCursor *context, RangeLookup *lookup, u8 action) {
    u32 pointer;
    u32 byteSize;
    u32 size;
    u32 i;
    u32 destructor;
    u32 inRegister = action & 0x20;
    u32 sizeInRegister;
    u32 object;
    u32 bytes;
    const u8 *next;

    next = ReadPackedS32(lookup->item + 1, &pointer);
    sizeInRegister = *next++ & 0x20;
    next = ReadPackedS32(next, &byteSize);
    next = ReadPackedU32(next, &size);
    next = ReadRecordWord(next, &destructor);
    if (inRegister) {
        object = context->slots[pointer];
    } else {
        object = *(u32 *)(context->base + pointer);
    }
    bytes = sizeInRegister ? context->slots[byteSize] : *(u32 *)(context->base + byteSize);
    object += bytes;
    for (i = _u32_div_f(bytes, size); i != 0; i--) {
        object -= size;
        ((UnwindDestructor)destructor)(object, -1);
    }
    lookup->item = (u8 *)next;
}

// Kind 19: skipped, it has no effect here.
static inline void Unwind_SkipKind19(RangeLookup *lookup) {
    u32 value;

    lookup->item = (u8 *)ReadPackedS32(lookup->item + 1, &value);
}

// Exception_UnwindStack (0x0200b714, provisional name): carries out the action records of the frames from the throw up
// to the record catcher, the handler that Exception_FindHandler found: the destructors of all objects in between.
void Exception_UnwindStack(RecordCursor *context, RangeLookup *lookup, const u8 *catcher) {
    u8 action;

// A destructor that throws while the stack is unwound ends the program: the compiler covers the function with a
// terminate record (kind 14).
#pragma exception_terminate
    for (;;) {
        if (lookup->item == NULL) {
            u32 returnAddress = Slot_RestoreFromStack(context, lookup);

            RangeLookup_Resolve(returnAddress, lookup);
            if (lookup->data == NULL) {
                CallHook_0200c55c();
            }
            PackedRec_Parse(context, lookup);
            if (lookup->item == NULL) {
                continue;
            }
        }
        action = *lookup->item;
        switch (action & 0x1f) {
        case 1:
            Unwind_Branch(lookup);
            break;
        case 2:
            Unwind_DestroyLocal(context, lookup);
            break;
        case 3:
            Unwind_DestroyLocalCond(context, lookup, action);
            break;
        case 4:
            Unwind_DestroyLocalPointer(context, lookup, action);
            break;
        case 5:
            Unwind_DestroyLocalArray(context, lookup);
            break;
        case 6:
            Unwind_DestroyBase(context, lookup, action);
            break;
        case 7:
            Unwind_DestroyMember(context, lookup, action);
            break;
        case 8:
            Unwind_DestroyMemberCond(context, lookup, action);
            break;
        case 9:
            Unwind_DestroyMemberArray(context, lookup, action);
            break;
        case 10:
            Unwind_DeletePointer(context, lookup, action);
            break;
        case 11:
            Unwind_DeletePointerCond(context, lookup, action);
            break;
        case 12:
            if (catcher == lookup->item) {
                return;
            }
            Unwind_SkipCatchBlock(lookup);
            break;
        case 13:
            Unwind_ActiveCatchBlock(context, lookup);
            break;
        case 15:
            if (catcher == lookup->item) {
                return;
            }
            Unwind_SkipSpecification(lookup);
            break;
        case 16:
            Unwind_DestroyBaseVtt(context, lookup, action);
            break;
        case 17:
            Unwind_DestroyBaseVttPointer(context, lookup, action);
            break;
        case 18:
            Unwind_DestroyVariableArray(context, lookup, action);
            break;
        case 19:
            Unwind_SkipKind19(lookup);
            break;
        default:
            CallHook_0200c55c();
            break;
        }
        if (action & 0x80) {
            lookup->item = NULL;
        }
    }
}
