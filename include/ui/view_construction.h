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
    s32 entryCount;
    u8 unk_3c[0x5d - 0x3c];
    u8 cursor;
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

    u16 name[7];       // 0x34: entered characters
    s8 nameLength;     // 0x42: characters entered; 0 makes B leave the screen, 6 hides the name cursor
    u8 registerTimer;  // 0x43: counts down 0x1e frames while the new file is made (entry_regist)
    u8 cursorMove;     // 0x44: 0 idle, 1 start a move of the cursor objects, 2 moving
    u8 blinkTimer;     // 0x45: 0..0x3c, the name cursor shows while below 0x1e
    s8 group;          // 0x46: 0 the character grid, 1 to 4 the buttons of the bottom row
    s8 charSet;        // 0x47: character set toggled by L and R (0 or 1)
    s8 redrawTimer;    // 0x48: frames until the screen is redrawn after a backspace
    u8 exitState;      // 0x49
    s16 selIndex;      // 0x4a: column * 5 + row
    s8 row;            // 0x4c: 0..5
    s8 column;         // 0x4d: 0..12
    s8 messageTimer;   // 0x4e: frames before A closes the message shown after a new file was made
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
extern groupCreateUIView playStyleGroupCreateView;


extern nameEntryUIView fileSelNameEntryView;
extern modeSelUIView fileSelModeSelView;
extern UIViewConstructionGuards uiViewGuards;
extern playStyleSelUIView modeSelPlayStyleView;
}

#endif
