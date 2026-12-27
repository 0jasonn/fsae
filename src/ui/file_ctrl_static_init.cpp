#pragma define_section init ".init" RX
#pragma section init begin
#include "ui/widget/baseduiview.h"
#include "ui/fileselui.h"
// Placement form of operator new, used to construct the controller in its static storage.
#pragma use_simple_stdpnew on
inline void *operator new(size_t, void *p) throw() { return p; }

class fileSelUIViewCtrl : public basedUIView {
public:
    virtual void vfunc0(); // initialize
    virtual void vfunc1(); // update
    virtual void vfunc2(); // finalize
    virtual void enter(); // viewWillApper
    virtual void leave(); // viewDidDisapper
    virtual void serialize(u8 **);
    virtual void deserialize(u8 **);
    u8 unk_030[0x3c - 0x30];
    u8 unk_03c[0x400];
    UIObject uiObjects[0x60];
    u8 uiObjectCount, selectedSlot, pendingFlag, unk_253f;
    void *screenResources, *oamBuffer;
    OBJInfo objInfo;
    u16 oamCount; u8 unk_25aa[2];
    ScreenBgSlot slotsA[4], slotsB[4];
    void *bg1ScreenBuffer, *bg2ScreenBuffer, *bgCharBuffer;
};
// Static initialiser: constructs the file select controller in place, with its members.
extern "C" void __sinit_020df458(void) {
    ::new (&fileSelCtrl) fileSelUIViewCtrl;
}
#pragma use_simple_stdpnew reset
#pragma section init end

