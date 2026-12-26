#include "sdk/msl/msl_file.h"

// Flushes every open stream; -1 when one of them failed.
s32 __flush_all() {
    s32 result = 0;
    s32 index = 1;
    MslFile *file = __files;
    while (file != NULL) {
        if (file->mode.fileKind != 0 && fflush(file) != 0) {
            result = -1;
        }
        if (index < 3) {
            file = &__files[index++];
        } else {
            file = NULL;
        }
    }
    return result;
}
