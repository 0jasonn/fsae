#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_stream_api.h"
#include "knife/message/text_stream_utf8.h"

// Character readers of the NITRO-System 2D fonts (0x020c6f2c to 0x020c7018): one character from a UTF-16, UTF-8,
// Shift-JIS or single-byte stream; each advances the cursor.

// TextStream_ReadU16 (provisional name): the halfword at the cursor; the cursor moves two bytes on.
extern "C" u16 TextStream_ReadU16(u8 *self);
u16 TextStream_ReadU16(u8 *self) {
    u8 *cursor;
    u16 value;

    cursor = *(u8 **)self;
    value = *(u16 *)cursor;
    *(u8 **)self = cursor + 2;
    return value;
}

// Reads one 1-, 2-, or 3-byte UTF-8 code point and advances the stream cursor.
extern "C" u16 TextStream_ReadUtf8(u8 *self) {
    u8 *cursor = *(u8 **)self;
    u8 first = cursor[0];
    u16 value = first;

    if ((first & 0x80) == 0) {
        *(u8 **)self = cursor + 1;
    } else if ((first & 0xe0) == 0xc0) {
        value = (u16)(((first & 0x1f) << 6) | (cursor[1] & 0x3f));
        *(u8 **)self = cursor + 2;
    } else {
        value = (u16)(((u32)(first & 0x1f) << 12) | ((cursor[1] & 0x3f) << 6) | (cursor[2] & 0x3f));
        *(u8 **)self = cursor + 3;
    }

    return value;
}

// Read a Shift-JIS character and advance by the encoded length.
u16 TextStream_ReadSjis(u8 *self) {
    u8 *cursor = *(u8 **)self;
    u8 lead = cursor[0];
    u16 value;

    if (lead < 0x81) {
        goto check_high_lead;
    }
    if (lead < 0xa0) {
        goto read_pair;
    }
check_high_lead:
    if (lead < 0xe0) {
        goto read_byte;
    }
read_pair:
    value = (u16)((lead << 8) | cursor[1]);
    *(u8 **)self += 2;
    goto done;
read_byte:
    *(u8 **)self += 1;
    value = lead;
done:
    return value;
}

// TextStream_ReadU8 (provisional name): the byte at the cursor; the cursor moves one byte on.
u8 TextStream_ReadU8(u8 *self) {
    u8 *cursor;
    u8 value;

    cursor = *(u8 **)self;
    value = *cursor;
    *(u8 **)self = cursor + 1;
    return value;
}
