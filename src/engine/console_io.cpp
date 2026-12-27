#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/console_io.h"
#include "engine/stub_ret0_api.h"

// Console input and output of the C library: the (empty) device hooks and the read, write and close procedures of the
// standard streams.

void Stub_0200b128(void);

// Calls the empty hook Stub_0200b128 (run by __exit).
void Forward_0200b10c(void) {
    Stub_0200b128();
}

// Empty output hook for one character.
void Stub_0200b118(const u8 *data) {
}

// Empty output hook for a string.
void Stub_0200b11c(const u8 *data) {
}

// Input hook: returns 0, there is no console input.
int Stub_0200b120(void) {
    return 0;
}

// Empty exit hook.
void Stub_0200b128(void) {
}

// Read at most the requested capacity, including a terminating CR or LF in the count.
extern "C" s32 Console_Read(void *self, u8 *buffer, u32 *count);
s32 Console_Read(void *self, u8 *buffer, u32 *count) {
    u32 index = 0;
    u32 capacity = *count;

    for (; index < capacity; index++) {
        s32 character = Stub_0200b120();
        u32 byte = (u32)character & 0xff;

        buffer[index] = (u8)character;
        if (byte == '\r' || byte == '\n') {
            *count = index + 1;
            break;
        }
    }
    return 0;
}

// Write procedure of the standard streams: hands the text to the string hook and its last byte to the character hook
// (the byte is replaced by NUL in buffer).
extern "C" int Console_Write(void *self, u8 *buffer, u32 *count) {
    if (*count > 1) {
        u8 last = buffer[*count - 1];
        buffer[*count - 1] = 0;
        Stub_0200b11c(buffer);
        Stub_0200b118(&last);
    } else {
        Stub_0200b118(buffer);
    }
    return 0;
}

// Returns 0 (the close procedure of the standard streams).
u32 Console_Close(u32 a, u32 b, u32 c, u32 d) {
    return 0;
}
