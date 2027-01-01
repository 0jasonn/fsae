#ifndef KNIFE_COMM_COMM_H
#define KNIFE_COMM_COMM_H

// Communication (com_*, keysync, comerror) functions shared by the B units. Original signatures from the debug build.
#include "engine/functions.h"

void ComStart(u8 request);               // original ComStart(unsigned char)
void ComRequest(u8 request);             // original ComRequest(unsigned char)
int CommStatusSync(u8 status);           // original CommStatusSync(unsigned char)
int CommErrorCheck(u32 a);               // original CommErrorCheck(unsigned long)
void key_update(u8 playerNo);            // original key_update(unsigned char)
void frame_ack(void);                    // original frame_ack()
void com_machiuke(void);                 // request handlers, see comRequestFuncs (com_main.cpp)
void com_randomsync(void);
void com_keysync(void);
void com_waitsync(void);
void keysync_init(void);                 // the two steps of com_keysync (game/keysync.cpp)
void keysync_move(void);
s32 GetMyPlayerNo(void);
void ComFinishNoResult(void);                // ComFinish(0), C++ linkage
extern "C" int Knife_Comm_WirelessManager_getFrameFlag(void *manager); // nonzero: finished (provisional name)

#endif
