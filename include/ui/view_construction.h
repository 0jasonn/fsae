#ifndef UI_VIEW_CONSTRUCTION_H
#define UI_VIEW_CONSTRUCTION_H

#include "ui/widget/baseduiview.h"
#include "ui/fileselui_view.h"

// Guard words shared by the original UI translation unit's local static views.
struct UIViewConstructionGuards {
    u32 groupCreateRoot;
    u32 fileSelectMode;
    u32 playStyleRoot;
    u32 modeSelectPlayStyle;
    u32 playStyleChild;
    u32 fileSelectRoot;
    u32 fileSelectChild;
    u32 groupCreateChild;
    basedUIView groupCreateBase;  // 0x20: root child view of the group create screen (data_0217e2f4)
    basedUIView fileSelectBase;   // 0x50: root child view of the file select screen (data_0217e324)
    basedUIView playStyleBase;    // 0x80: root child view of the play style screen (data_0217e354)
};

// Native construction type for the procedural PlayStyleSelUIView layout.
class playStyleSelUIView : public basedUIView {
public:
    void vfunc0();
    void vfunc1();
    void vfunc2();
    void enter();
    void leave();

    basedUIView *rootView;
    basedUIView *secondView;
    s32 unk_38;
    u8 unk_3c[0x5d - 0x3c];
    u8 unk_5d;
};

// Native construction types of the file select child views (local static objects of fileSelUIView_initialize)
class modeSelUIView : public basedUIView {
public:
    virtual void vfunc0(void);
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
};

class nameEntryUIView : public basedUIView, public KnifeTextProvider {
public:
    virtual void vfunc0(void);
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
    virtual s32 getText(void *text, u32 textId, s32 language);
};

class groupCreateUIView : public basedUIView {
public:
    virtual void vfunc0(void);
    virtual void vfunc1(void);
    virtual void vfunc2(void);
    virtual void enter(void);
    virtual void leave(void);
};

extern "C" {
extern groupCreateUIView data_0217e498;


extern nameEntryUIView data_0217e384;
extern modeSelUIView data_0217e434;
extern UIViewConstructionGuards data_0217e2d4;
extern playStyleSelUIView data_0217e3d4;
}

#endif
