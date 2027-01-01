#ifndef KNIFE_COMM_SINGLEPLAY_H
#define KNIFE_COMM_SINGLEPLAY_H

#include "knife/comm/single_play.h"
#include "knife/comm/singleplay_init.h"

extern "C" {
void Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(void *self);
}

// The single play object with its constructor and destructor (original class Knife::Single::SinglePlay, functions in
// knife/comm/singleplay.cpp). The constructor sets up the log list and runs Initialize, the destructor runs Initialize again.
struct SinglePlayObject : SinglePlayWork {
    SinglePlayObject() {
        Knife_Single_SinglePlay_SinglePlayLogList_SinglePlayLogList(&logList);
        Knife_Single_SinglePlay_Initialize(this);
    }
    ~SinglePlayObject() {
        Knife_Single_SinglePlay_Initialize(this);
    }
};

#endif
