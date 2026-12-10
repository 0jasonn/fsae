#ifndef SDK_FS_STDCONV_WRAP_API_H
#define SDK_FS_STDCONV_WRAP_API_H

// Functions defined in src/engine/stdconv_wrap*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 StdConv_SjisToUnicode(void *a, void *b, void *c, void *d, void *e);
u32 StdConv_UnicodeToSjis(void *a, void *b, void *c, void *d, void *e);
#ifdef __cplusplus
}
#endif

#endif
