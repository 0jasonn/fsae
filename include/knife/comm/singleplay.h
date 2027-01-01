#ifndef KNIFE_COMM_SINGLEPLAY_H
#define KNIFE_COMM_SINGLEPLAY_H

// The member SinglePlayLogList::Initialize (0x0209a060) under its mangled name. Declared extern "C" with the mangled name so
// that an asm body can refer to it; the symbol is the same as the C++ one.
extern "C" void _ZN5Knife6Single10SinglePlay17SinglePlayLogList10InitializeEv(void *self);
extern "C" {
void *Knife_Single_SinglePlay_dtor_SinglePlay(void *self);
}

#endif
