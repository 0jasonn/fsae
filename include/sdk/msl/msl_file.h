#ifndef SDK_MSL_MSL_FILE_H
#define SDK_MSL_MSL_FILE_H

// Metrowerks Standard Library C stream support (the stdio FILE object and its buffer routines).
#include "types.h"

// Stream mode bits (offset 0x04).
typedef struct MslFileModes {
    u32 openMode : 2;
    u32 ioMode : 3;      // bit 0 read, bit 1 write
    u32 bufferMode : 2;  // 0 unbuffered, 1 line buffered, 2 fully buffered
    u32 fileKind : 3;    // 0 closed
    u32 orientation : 2; // 0 undecided, 1 byte, 2 wide
    u32 binaryIo : 1;
    u32 reserved : 19;
} MslFileModes;

// Stream state (offset 0x08).
typedef struct MslFileState {
    u32 ioState : 3; // 0 neutral, 1 writing
    u32 freeBuffer : 1;
    u32 reserved : 28;
    u8 eof;
    u8 error;
} MslFileState;

typedef struct MslFile {
    u32 handle;                                // 0x00
    MslFileModes mode;                         // 0x04
    MslFileState state;                        // 0x08
    u8 unk_10[8];                              // 0x10
    u32 position;                              // 0x18
    u8 *buffer;                                // 0x1c
    u32 bufferSize;                            // 0x20
    u8 *bufferPtr;                             // 0x24
    u32 bufferLen;                             // 0x28
    u32 bufferAlignmentMask;                   // 0x2c
    u32 savedBufferLen;                        // 0x30
    u32 bufferPos;                             // 0x34
    void *positionProc;                        // 0x38
    void *readProc;                            // 0x3c
    s32 (*writeProc)(u32, u32, s32 *, u32);    // 0x40
    void *closeProc;                           // 0x44
    u32 refCon;                                // 0x48
} MslFile;

#ifdef __cplusplus
extern "C" {
#endif
extern MslFile __files[3]; // stdin, stdout, stderr
// Prepares the buffer of the stream for the next transfer (src/engine/timer.cpp).
void __prep_buffer(MslFile *file);
// Writes the buffered bytes out; written gets the number of bytes when it is not NULL (src/engine/timer_advance.cpp).
s32 __flush_buffer(MslFile *file, s32 *written);
// Flushes the stream, or every open one for NULL (src/engine/entry_update.cpp).
s32 fflush(MslFile *file);
s32 __flush_all(void);
// Writes count items of size bytes from ptr to the stream; returns the number of complete items written.
u32 __fwrite(const void *ptr, u32 size, u32 count, MslFile *file);
#ifdef __cplusplus
}
#endif

#endif
