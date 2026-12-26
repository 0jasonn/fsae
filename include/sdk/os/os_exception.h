#ifndef SDK_OS_OS_EXCEPTION_H
#define SDK_OS_OS_EXCEPTION_H

// TwlSDK OS exception handling: the handler installed in the exception vector of the shared area (0x02fffd9c) saves
// the context to OSi_ExContext and calls the user handler.
#include "types.h"

// Exception state (OSi_ExceptionState; dsd names +4 OSi_UserExceptionHandlerArg and +0xc OSi_UserExceptionHandler).
typedef struct OsExceptionState {
    /* 00 */ u32 handler;         // debugger handler found in the vector (0 when outside 0x02600000-0x027fffff);
                                  // OSi_ExceptionHandler calls it first
    /* 04 */ u32 userHandlerArg;          // argument of the user handler at +0xc
    /* 08 */ u32 sharedHandler;   // vector value read by OS_InitException
    /* 0c */ u32 userHandler;         // user handler, called with (context, +4); none when 0
} OsExceptionState;

extern OsExceptionState OSi_ExceptionState;
extern u8 OSi_ExContext[];        // exception context saved by OSi_SetExContext

#ifdef __cplusplus
extern "C" {
#endif
void OS_InitException(void);
// Hand-written ARM.
void OSi_ExceptionHandler(void);
void OSi_GetAndDisplayContext(void);
void OSi_SetExContext(void);
void OSi_DisplayExContext(void);         // calls the user handler with the protection unit on
#ifdef __cplusplus
}
#endif

#endif
