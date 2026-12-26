#ifndef UI_WIDGET_CTRL_INIT_API_H
#define UI_WIDGET_CTRL_INIT_API_H

// Functions defined in src/engine/ctrl_init*.cpp.

#include "engine/entity.h"

extern "C" {
void ResPlayerPool_setupMain(void *selfv, void *arg);
void ResPlayerPool_setupSub(void *selfv, void *arg);
}

#endif
