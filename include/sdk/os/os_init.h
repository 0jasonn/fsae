#ifndef SDK_OS_OS_INIT_H
#define SDK_OS_OS_INIT_H

// TwlSDK OS start-up: OSi_InitCommon runs the library initialisers in order.
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
void func_0201556c(void);       // 0x0201556c, platform entry called after CARD_Init
void PMi_InitSend(void);        // 0x0201c8b8, src/sdk/pm/pmi_init.c
void OSi_InitPrevTitleId(void); // 0x02019fa0
#ifdef __cplusplus
}
#endif

extern u8 OSi_IdleThreadStack[200]; // 0x02129ac8, stack of the idle thread (OS_InitThread)

// Start-up block in the shared area at 0x02fffc30 (0xc bytes), reset to "nothing requested" by OSi_InitCommon.
typedef struct OsStartupBlock {
    u16 unk_00;         // 0x00: 0xffff
    u8 unk_02;          // 0x02: 0xff
    u8 unk_03;          // 0x03: 0xff
    u8 unk_04;          // 0x04: 0xff
    u8 flag0 : 1;       // 0x05: bits 0 and 1 cleared
    u8 flag1 : 1;
    u8 unk_05b2 : 6;
    u16 unk_06;         // 0x06: 0xffff
    u32 unk_08;         // 0x08: 0xffffffff
} OsStartupBlock;

#define OS_STARTUP_BLOCK (*(OsStartupBlock *)0x02fffc30)

#endif
