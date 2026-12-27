#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "sdk/msl/msl_file.h"

// Stream buffer handling of the C library (buffer_io): preparing and flushing the buffer of a stream.

// Empty: __flush_buffer calls it for text streams (probably the newline conversion).
void File_ConvertNewlines(void) {
}

// Prepares the buffer of the stream for the next transfer: the buffer pointer goes back to the start, and the length is
// what is left of the buffer after the aligned file position.
void __prep_buffer(MslFile *file) {
    file->bufferPtr = file->buffer;
    file->bufferLen = file->bufferSize - (file->position & file->bufferAlignmentMask);
    file->bufferPos = file->position;
}

extern "C" void _Z20File_ConvertNewlinesv(u8 *buffer, u32 *length);

// Writes the bytes between buffer and bufferPtr through the write procedure of the stream and advances the position. The
// empty stub (probably the newline conversion of text streams) is skipped for binary streams. A nonzero result of the
// write procedure is returned; otherwise the buffer is prepared again.
s32 __flush_buffer(MslFile *file, s32 *written) {
    s32 *out = written;
    MslFile *stream = file;
    s32 result;
    s32 length;

    length = stream->bufferPtr - stream->buffer;
    if (length != 0) {
        stream->bufferLen = length;
        if (stream->mode.binaryIo == 0) {
            _Z20File_ConvertNewlinesv(stream->buffer, &stream->bufferLen);
        }
        result = stream->writeProc(stream->handle, (u32)stream->buffer, (s32 *)&stream->bufferLen, stream->refCon);
        if (out != NULL) {
            *out = stream->bufferLen;
        }
        if (result != 0) {
            return result;
        }
        stream->position += stream->bufferLen;
    }
    __prep_buffer(stream);
    return 0;
}
