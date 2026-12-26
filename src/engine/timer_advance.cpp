#include "sdk/msl/msl_file.h"

extern "C" void _Z13Stub_020056e8v(u8 *buffer, u32 *length);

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
            _Z13Stub_020056e8v(stream->buffer, &stream->bufferLen);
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
