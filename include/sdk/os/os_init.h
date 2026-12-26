#ifndef SDK_OS_OS_INIT_H
#define SDK_OS_OS_INIT_H

// TwlSDK OS start-up: OSi_InitCommon runs the library initialisers in order.
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
void MI_InitWramManager(void);       // 0x0201556c, platform entry called after CARD_Init
void PM_Init(void);        // 0x0201c8b8, src/sdk/pm/pmi_init.c
void OSi_InitPrevTitleId(void); // 0x02019fa0
#ifdef __cplusplus
}
#endif

extern u8 OSi_IdleThreadStack[200]; // 0x02129ac8, stack of the idle thread (OS_InitThread)

// Start-up block in the shared area at 0x02fffc30 (0xc bytes), reset to "nothing requested" by OSi_InitCommon.
typedef struct OsStartupBlock {
    u16 moduleId;         // 0x00: 0xffff
    u8 exLsiId0;          // 0x02: 0xff
    u8 exLsiId1;          // 0x03: 0xff
    u8 exLsiId2;          // 0x04: 0xff
    u8 isAgbCartridge : 1;       // 0x05: bits 0 and 1 cleared
    u8 detectPull : 1;
    u8 unk_05b2 : 6;
    u16 makerCode;         // 0x06: 0xffff
    u32 gameCode;         // 0x08: 0xffffffff
} OsStartupBlock;

#define OS_STARTUP_BLOCK (*(OsStartupBlock *)0x02fffc30)

#endif
