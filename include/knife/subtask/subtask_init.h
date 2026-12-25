#ifndef KNIFE_SUBTASK_SUBTASK_INIT_H
#define KNIFE_SUBTASK_SUBTASK_INIT_H

#include "engine/functions.h"
#include "knife/subtask/subtask.h"

// Subtask init and title helpers from 0x0209bad8 to 0x0209c88c that other units do not declare yet.
extern "C" void subTask_init_bg3(int a, int b, int c);
extern "C" void subTask_init_bg2(int a, int b, int c);
extern "C" void subTask_init_bg2_lang(int a, int b);
extern "C" void subTask_init_obj_lang(int a, int b);
extern "C" void Knife_Message_setPendingPtr(u32 a);
void func_020827a8(s32 a); // C++ name _Z13func_020827a8l
extern "C" {
extern u8 data_02fe00a8[]; // the status work block (DTCM, 0x948 bytes)
void subTaskInit(void);
void subTaskEffect(void);
void subTaskInit_lang(int language);
}

void subTask_wall_paper_init(void); // 0x0209d78c, C++ linkage

#endif
