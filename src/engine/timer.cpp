#include "sdk/msl/msl_file.h"

// Prepares the buffer of the stream for the next transfer: the buffer pointer goes back to the start, and the length is
// what is left of the buffer after the aligned file position.
void __prep_buffer(MslFile *file) {
    file->bufferPtr = file->buffer;
    file->bufferLen = file->bufferSize - (file->position & file->bufferAlignmentMask);
    file->bufferPos = file->position;
}
