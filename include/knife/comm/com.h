#ifndef KNIFE_COMM_COM_H
#define KNIFE_COMM_COM_H

#include "engine/entity.h"

#include "engine/com_work.h"

void ComFinish(u32 a);                    // original ComFinish(unsigned long)
extern "C" {
void ComIdle(void);
void func_020281ac(void);
}

#endif
