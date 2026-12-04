#include "engine/functions.h"
#include "sdk/msl/msl_file.h"
#include "engine/engine_bytes_api.h"
#include "engine/timer_advance.h"
#include "game/ringbuf_printf.h"
#include "knife/message/text_tokenizer.h"

// Writes count items of size bytes from ptr to the stream through its buffer (MSL __fwrite). A binary stream that is
// not buffered passes large writes to the stream's write procedure directly. Timer_Snapshot is MSL __prep_buffer,
// Timer_Advance is __flush_buffer, CopyBytes is memcpy and FindByteBackward is memrchr.
u32 __fwrite(const void *ptr, u32 size, u32 count, MslFile *file) {
    u32 bytesToGo;
    u32 zero = 0;
    u8 *writePtr = (u8 *)ptr;
    u32 bytesWritten;
    u8 *newline;
    s32 numBytes;
    u32 alwaysBuffer;

    if (func_020083d0(file, 0) == 0) {
        func_020083d0(file, -1);
    }
    bytesToGo = size * count;
    if (bytesToGo == 0 || file->state.error != 0 || file->mode.fileKind == 0) {
        return 0;
    }
    alwaysBuffer = 1;
    if (file->mode.binaryIo != 0 && file->mode.bufferMode != 2 && file->mode.bufferMode != 1) {
        alwaysBuffer = 0;
    }
    if (file->state.ioState == 0 && (file->mode.ioMode & 2) != 0) {
        file->state.ioState = 1;
        Timer_Snapshot(file);
    }
    if (file->state.ioState != 1) {
        file->state.error = 1;
        file->bufferLen = 0;
        return 0;
    }
    bytesWritten = 0;
    if (bytesToGo != 0 && (file->bufferPtr != file->buffer || alwaysBuffer)) {
        file->bufferLen = file->bufferSize - (file->bufferPtr - file->buffer);
        do {
            newline = (u8 *)zero;
            numBytes = file->bufferLen;
            if ((u32)numBytes > bytesToGo) {
                numBytes = bytesToGo;
            }
            if (file->mode.bufferMode == 1 && numBytes != 0) {
                newline = FindByteBackward(writePtr, '\n', numBytes);
                if (newline != NULL) {
                    numBytes = newline + 1 - writePtr;
                }
            }
            if (numBytes != 0) {
                CopyBytes(file->bufferPtr, writePtr, numBytes);
                writePtr += numBytes;
                bytesToGo -= numBytes;
                file->bufferPtr += numBytes;
                file->bufferLen -= numBytes;
            }
            if (file->bufferLen == 0 || newline != NULL || file->mode.bufferMode == 0) {
                if (Timer_Advance((TimerAdvanceRec *)file, NULL) != 0) {
                    file->state.error = 1;
                    file->bufferLen = 0;
                    bytesToGo = 0;
                    break;
                }
            }
            bytesWritten += numBytes;
        } while (bytesToGo != 0 && alwaysBuffer);
    }
    if (bytesToGo != 0 && !alwaysBuffer) {
        u8 *savedBuffer = file->buffer;
        u32 savedSize = file->bufferSize;
        file->buffer = writePtr;
        file->bufferSize = bytesToGo;
        file->bufferPtr = writePtr + bytesToGo;
        if (Timer_Advance((TimerAdvanceRec *)file, &numBytes) != 0) {
            file->bufferLen = zero;
            file->state.error = 1;
        } else {
            bytesWritten += numBytes;
        }
        file->buffer = savedBuffer;
        file->bufferSize = savedSize;
        Timer_Snapshot(file);
        file->bufferLen = zero;
    }
    if (file->mode.bufferMode != 2) {
        file->bufferLen = zero;
    }
    return bytesWritten / size;
}
