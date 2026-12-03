#pragma define_section init ".init" RX
#pragma section init begin
#include "ui/widget/baseduiview.h"
#include "ui/fileselui.h"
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
    u8 unk_253c, unk_253d, pendingFlag, unk_253f;
    void *unk_2540, *oamBuffer;
    u8 unk_2548[0x25a8 - 0x2548];
    u16 oamCount; u8 unk_25aa[2];
    FileSelSlot slotsA[4], slotsB[4];
    void *unk_26ac, *unk_26b0, *unk_26b4;
};
extern "C" u8 data_0217e6f0[];
extern "C" void __sinit_020df458(void) {
    ::new (data_0217e6f0) fileSelUIViewCtrl;
}
#pragma use_simple_stdpnew reset
#pragma section init end

