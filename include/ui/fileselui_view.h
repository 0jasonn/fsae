#ifndef UI_FILESELUI_VIEW_H
#define UI_FILESELUI_VIEW_H

// fileSelUIView: the file select screen (the view that owns the file list). Layout of the fields the functions use is
// named as they are matched; the view derives from basedUIView, so +0x0c is viewStack (the objects) and +0x2c the
// stack index (the focus index in the notes).

#include "types.h"
#include "ui/widget/baseduiview.h"

// Layout of the fields used by serialize and deserialize (0x30 and 0x44 are not named yet)
typedef struct FileSelUIView {
    /* 00 */ basedUIView base;
    /* 30 */ u8 unk_30[0x34 - 0x30];
    /* 34 */ basedUIView *baseView; // child views, serialized through vtable slot 5 (deserialize: slot 6)
    /* 38 */ basedUIView *modeSelView;
    /* 3c */ basedUIView *nameEntryView;
    /* 40 */ u8 cursor;
    /* 41 */ u8 state;
    /* 42 */ u8 isListHidden;
    /* 43 */ u8 needsRedraw;
    /* 44 */ u8 unk_44;
    /* 45 */ u8 timer; // frame counter of the error and wait states of update
    /* 46 */ u8 unk_46[0x48 - 0x46];
    /* 48 */ u32 savedStateCount;
    /* 4c */ u8 savedStates[0x20];
} FileSelUIView;

extern "C" {
void fileSelUIView_initialize(FileSelUIView *self);
void fileSelUIView_errorFileInit(void *self);
void fileSelUIView_serialize(FileSelUIView *self, u8 **buf);
void fileSelUIView_deserialize(FileSelUIView *self, u8 **buf);
}

extern "C" {
void fileSelUIView_update(FileSelUIView *self);
void fileSelUIView_resetFileTagPos(FileSelUIView *self, s32 a, s32 b);
void fileSelUIView_resetLinkPos(FileSelUIView *self, s32 a, s32 b);
void fileSelUIView_viewWillApper(FileSelUIView *self);
void fileSelUIView_setupTextRender(FileSelUIView *self);
}

// Second base of fileSelUIView (vptr at +0x30): the vtable entry is the thunk fileSelUIView_getText_adjust
class KnifeTextProvider {
public:
    virtual s32 getText(void *text, u32 textId, s32 language);
};

// Native class of the file select view, used to construct the local static object fileSelViewStorage in
// fileSelUIViewCtrl_initialize (placement new; only the vtables are stored). The member functions are the extern "C"
// functions of the same names.
class fileSelUIView : public basedUIView, public KnifeTextProvider {
public:
    virtual void vfunc0(void);
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
    virtual void serialize(u8 **buf);
    virtual void deserialize(u8 **buf);
    virtual s32 getText(void *text, u32 textId, s32 language);
};

// Text record written by getText (the layout of Knife::Message::Text used by the file list)
typedef struct FileSelText {
    u32 handle;
    u8 *str;
    u32 kind;
} FileSelText;

#endif
