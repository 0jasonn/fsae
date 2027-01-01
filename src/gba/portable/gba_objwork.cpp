#include "engine/functions.h"
#include "engine/objwork.h"
#include "engine/random.h"
#include "engine/vblank_request.h"
#include "game/check.h"
#include "game/common_tables.h"

// C++ version of src/gba/gba_objwork.s for the portable build: the collision list, the random number generator and a few bit
// helpers. Same behaviour as the assembly, not the same bytes.

#define CHECK_RANGE 0x38 // candidates are at most this many pixels away in x and y

// Bits of Entity.statusFlags used by the collision check
#define STATUS_CAN_TOUCH 0x80    // takes part in the check
#define STATUS_IGNORE_TIMERS 0x40 // also while it is stunned or invulnerable after a hit

#define CONTACT_TOUCHED 0x80 // Entity.contactFlags: touched this frame, the lower bits are the kind of attack

extern "C" {
u32 GbaUDiv(u32 dividend, u32 divisor);
}

// Runs the hit test on every slot of the collision list and its candidates. A pair that touches remembers the other side and its
// kind of attack. Called once per frame by CheckHits.
void CheckHitPairs(void) {
    CheckSlot *first = checkListHead;
    CheckSlot *slot = first;

    if (slot == NULL) {
        return;
    }
    do {
        int count = slot->count;

        if (count != 0) {
            Entity *e = slot->entity;
            u8 status = e->statusFlags; // as it was before the first hit of this slot

            if (status & STATUS_CAN_TOUCH) {
                int i;

                for (i = 0; i < count; i++) {
                    Entity *other = slot->candidates[i];

                    if (!(other->statusFlags & STATUS_CAN_TOUCH)) {
                        continue;
                    }
                    if (!((status | other->statusFlags) & STATUS_IGNORE_TIMERS)) {
                        if (other->confusedTime != 0 && e->objKind == 1) {
                            continue;
                        }
                        if (e->iframes != 0 || other->iframes != 0) {
                            continue;
                        }
                    }
                    if (HitTestPair(e, other)) {
                        other->contactFlags = e->hurtType | CONTACT_TOUCHED;
                        other->contactedEntity = e;
                        e->contactFlags = other->hurtType | CONTACT_TOUCHED;
                        e->contactedEntity = other;
                    }
                }
            }
        }
        slot = slot->next;
    } while (slot != first && slot != NULL);
}

// TRUE when b is at most CHECK_RANGE pixels from a
static inline BOOL isInCheckRange(s16 a, s16 b) {
    return (u32)((u16)a + CHECK_RANGE - (u16)b) <= CHECK_RANGE * 2;
}

// Adds an object to the candidates of every slot that it can touch: its collision mask has the group of the slot's object, both
// are on the same layer and near each other. Objects of kind 3 keep the number of such slots. Called by ObjMove after each
// object.
void RegistCheckTarget(Entity *e) {
    u8 found = 0;

    if (e->statusFlags & STATUS_CAN_TOUCH) {
        CheckSlot *first = checkListHead;
        CheckSlot *slot = first;

        if (slot != NULL) {
            do {
                Entity *other = slot->entity;

                if (other != NULL && other != e && (other->statusFlags & STATUS_CAN_TOUCH) &&
                    (flagBits[other->statusFlags & 0xf] & e->collisionMask) &&
                    isInCheckRange(e->x.HALF.HI, other->x.HALF.HI) && isInCheckRange(e->y.HALF.HI, other->y.HALF.HI) &&
                    ((e->layer & other->layer) >> 14) != 0) {
                    found++;
                    if (slot->count < 32) {
                        slot->candidates[slot->count++] = e;
                    }
                }
                slot = slot->next;
            } while (slot != first && slot != NULL);
        }
    }
    if (e->objKind == 3) {
        e->unk_6b = found;
    }
}

// Next random number: the state times 3, rotated right by 13 bits.
u32 Random(void) {
    u32 value = randomSeed * 3;

    value = (value >> 13) | (value << 19);
    randomSeed = value;
    return value;
}

// Unsigned division of the assembly code; a division by 0 gives the largest number.
u32 GbaUDiv(u32 dividend, u32 divisor) {
    return divisor != 0 ? dividend / divisor : 0xffffffff;
}

// Adds a copy of size bytes from src to dest to the command queue of this frame (half drawBufferIndex of mdmaQueue): command
// byte 0, source, destination and size, all low byte first. Does nothing when the queue is full.
void QueueDma(u32 dest, void *src, u16 size) {
    u8 *out = (u8 *)mdmaQueueWritePtr;
    u8 *end = mdmaQueue + (drawBufferIndex != 0 ? 0x200 : 0x100);
    u32 source = (u32)src;
    int i;

    if (out + 11 >= end) {
        return;
    }
    *out++ = 0;
    for (i = 0; i < 4; i++) {
        *out++ = source >> (i * 8);
    }
    for (i = 0; i < 4; i++) {
        *out++ = dest >> (i * 8);
    }
    *out++ = size;
    *out++ = size >> 8;
    mdmaQueueWritePtr = (u32)out;
}

// Number of set bits.
u8 CountBits(u32 bits) {
    u8 count = 0;

    for (; bits != 0; bits &= bits - 1) {
        count++;
    }
    return count;
}

// Number of the lowest clear bit; 16 when all bits are set.
s32 FindFirstClearBit(u16 bits) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (!(bits & (1 << i))) {
            break;
        }
    }
    return i;
}

// Bit index of a bit array made of 32-bit words.
BOOL ReadBit(const u8 *bits, int index) {
    return (((const u32 *)bits)[(u32)index >> 5] >> (index & 31)) & 1;
}
