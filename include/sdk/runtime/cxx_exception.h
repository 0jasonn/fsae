#ifndef SDK_RUNTIME_CXX_EXCEPTION_H
#define SDK_RUNTIME_CXX_EXCEPTION_H

#include "types.h"

// Entry names are inferred from compiler-generated catch/throw calls and the original frame ABI.
// Runtime catch record used by the compiler-generated landing pad.
typedef struct CxxCatchCleanup {
    void *payload;
    u32 unk_04;
    void (*destroy)(void *payload, s32 deleteFlag);
} CxxCatchCleanup;

#ifdef __cplusplus
extern "C" {
#endif
// Compiler runtime entry; invoked with a catch record, and destroys its payload if present.
void __end__catch(CxxCatchCleanup *record);
// Compiler runtime entry. Captures the caller's live registers and frame for the unwinder;
// this is not an ordinary helper that can be substituted by a wrapper.
void __rethrow(void);
void __cxa_vec_partial_cleanup(u32 start, u32 end, u32 step, void (*callback)(u32));
void __cxa_vec_ctor(void *array, s32 count, u32 size, void *ctor, void *dtor);
void __cxa_vec_cleanup(void *array, s32 count, u32 size, void *dtor);
#ifdef __cplusplus
}
#endif

#endif
