#include "sdk/msl/msl_file.h"

// Flushes the stream, or every open one for NULL. A closed stream or one with an error fails with -1, a read-only one has
// nothing to flush. Only the writing state (1) writes the buffer; the other states go back to neutral. When the write
// fails, the error flag is set and -1 is returned.
s32 fflush(MslFile *file) {
    s32 result;

    if (file == NULL) {
        return __flush_all();
    }
    if (file->state.error != 0 || file->mode.fileKind == 0) {
        return -1;
    }
    if (file->mode.ioMode == 1) {
        return 0;
    }
    if (file->state.ioState >= 3) {
        file->state.ioState = 2;
    }
    if (file->state.ioState == 2) {
        file->bufferLen = 0;
    }
    if (file->state.ioState != 1) {
        file->state.ioState = 0;
        return 0;
    }
    result = __flush_buffer(file, NULL);
    if (result != 0) {
        s32 errorFlag = 1;
        file->state.error = errorFlag;
        file->bufferLen = 0;
        return errorFlag - 2;
    }
    file->state.ioState = 0;
    file->position = 0;
    file->bufferLen = 0;
    return 0;
}
