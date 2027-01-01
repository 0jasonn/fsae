#ifndef ACTOR_OBJECT_SET_HANDLERS_H
#define ACTOR_OBJECT_SET_HANDLERS_H

#include "global.h"

// Handlers of the set objects, called through setMoveTable (setmove.cpp) by object id.
void Set01(Entity *e);
void Set02(Entity *e);
void Set03(Entity *e);
void set04_typeDispatch(Entity *e);
void Pot(Entity *e);
void Set07(Entity *e);
void Set08(Entity *e);
void Set09(Entity *e);
void Set0a(Entity *e);
void set0b_dispatch(Entity *e);
void Set0c(Entity *e);
void set0d_typeDispatch(Entity *e);
void Set10(Entity *e);
void Set12(Entity *e);
void Set13(Entity *e);
void Set15(Entity *e);
void Set16(Entity *e);
void set17_run(Entity *e);
void Set18(Entity *e);
void Set19(Entity *e);
void Set1a(Entity *e);
void Set1b(Entity *e);
void Set1c(Entity *e);
void matsuri(Entity *e);
void Set1f(Entity *e);
void Set20(Entity *e);
void Set21(Entity *e);
void Set22(Entity *e);
void Set23(Entity *e);
void Set24(Entity *e);
void Set25(Entity *e);
void Set26(Entity *e);
void race_item_dispatch(Entity *e);
void oplogo_typeDispatch(Entity *e);
void Set29(Entity *e);
void Set2a(Entity *e);
void Set2b(Entity *e);
void Set2c(Entity *e);
void Set2e(Entity *e);
void Set2f(Entity *e);
void Set30(Entity *e);
void Set31(Entity *e);
void Set32(Entity *e);
void Set33(Entity *e);
void Set34(Entity *e);
void set35(Entity *e);
void Set36(Entity *e);
void set37(Entity *e);
void Set38(Entity *e);
void Set39(Entity *e);
void Set3a(Entity *e);
void Set3c(Entity *e);
void Set3d(Entity *e);
void Set3e(Entity *e);
void Set3f(Entity *e);
void Set40(Entity *e);
void Set41(Entity *e);
void Set42(Entity *e);
void Set43(Entity *e);
void Set48(Entity *e);
void Set49(Entity *e);
void Set4a(Entity *e);
void Set4b(Entity *e);
void Set4d(Entity *e);
void Set4e(Entity *e);
void Set4f(Entity *e);
void Set50(Entity *e);
void Set51(Entity *e);
void tame_dispatch(Entity *e);
void Set53(Entity *e);
void Set54(Entity *e);
void Set55(Entity *e);
void Set56(Entity *e);
void Set57(Entity *e);
void Set58(Entity *e);
void Set59(Entity *e);
void Set5a(Entity *e);
void Set5b(Entity *e);
void Set5c(Entity *e);
void Set5d(Entity *e);
void Set5e(Entity *e);
void Set5f(Entity *e);
void Set60(Entity *e);
void Set61(Entity *e);
void gufu_typeDispatch(Entity *e);
void offsw_main(Entity *e);
void rr_main(Entity *e);
void Set65(Entity *e);
void Set66(Entity *e);
void Set67(Entity *e);
void Set68(Entity *e);
void Set69(Entity *e);
void Set6a(Entity *e);
void Set6b(Entity *e);
void subTask_dispatch(Entity *e);

extern "C" { // gba code
void Set00(Entity *e);
void Set0f(Entity *e);
}

#endif
