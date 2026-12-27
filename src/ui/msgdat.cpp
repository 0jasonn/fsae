#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Functions in this file (original names from the debug build):
//   Knife_MsgReadPtrFromID

typedef struct MsgDatRead {
    u8 read;   // 0x00
    u8 unk_01;
    u16 msgId; // 0x02
} MsgDatRead;

// Marks the message data block as read for the given id; always returns 1
void *Knife_MsgReadPtrFromID(void *dat, u16 id) {
    MsgDatRead *block;

    block = (MsgDatRead *)dat;
    block->msgId = id;
    block->read = 1;
    return (void *)1;
}
