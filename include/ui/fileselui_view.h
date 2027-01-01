#ifndef UI_FILESELUI_VIEW_H
#define UI_FILESELUI_VIEW_H

// fileSelUIView: the file select screen (the view that owns the file list). It gives the text renderer the names of the
// three files.

#include "types.h"
#include "ui/widget/baseduiview.h"
#include "knife/message/rtinfo.h"

class fileSelUIView : public basedUIView, public Knife::Message::IExTextGetter {
public:
    virtual void vfunc0(void); // initialize
    virtual void vfunc1(void); // update
    virtual void vfunc2(void);
    virtual void enter(void); // viewWillApper
    virtual void leave(void); // viewDidDisapper
    virtual void serialize(u8 **buf);
    virtual void deserialize(u8 **buf);
    virtual bool getText(Knife::Message::Text *text, u32 textId, Knife::Message::Language language);

    /* 34 */ basedUIView *baseView; // child views
    /* 38 */ basedUIView *modeSelView;
    /* 3c */ basedUIView *nameEntryView;
    /* 40 */ s8 cursor;
    /* 41 */ u8 state;
    /* 42 */ u8 isListHidden;
    /* 43 */ u8 needsRedraw;
    /* 44 */ u8 unk_44;
    /* 45 */ u8 timer; // frame counter of the error and wait states of update
    /* 46 */ u8 unk_46[0x48 - 0x46];
    /* 48 */ u32 savedStateCount;
    /* 4c */ u32 savedStates[8];
};

extern "C" {
void fileSelUIView_errorFileInit(void *self);
void fileSelUIView_resetFileTagPos(fileSelUIView *self, s32 a, s32 b);
void fileSelUIView_resetLinkPos(fileSelUIView *self, s32 a, s32 b);
void fileSelUIView_setupTextRender(fileSelUIView *self);
void fileSelUIView_updateFileselScreen(fileSelUIView *self);
s32 fileSelUIView_checkSaveStatus(void *self);
BOOL fileSelUIView_moveOut_wait(void *self);
// The four moves of the file select objects: 0 in, 1 in again when coming back, 2 out to the next view, 3 out when
// going back
void fileSelUIView_move(void *self, s32 mode);
void fileSelUIView_moveIn(void *self);
void fileSelUIView_moveInReturn(void *self);
void fileSelUIView_moveOut(void *self);
void fileSelUIView_moveOutReturn(void *self);
}

#endif
