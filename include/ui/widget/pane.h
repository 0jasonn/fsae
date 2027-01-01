#ifndef UI_WIDGET_PANE_H
#define UI_WIDGET_PANE_H

// The panes of a page (layout library ntmv::m2d of the manual viewer): the class names are the ones in the ROM's type
// information, the member names are ours. A page is a tree of panes; the base class Pane only groups its children.
// The constructors are the plain functions X_init.

#include "types.h"
#include "engine/heap_vcall.h"

// One frame part of a 'wnd1' block
typedef struct PaneRecord {
    u16 id;          // 0x00: index into the table of the context (see PaneTable)
    u8 kind;         // 0x02
    u8 unk_03;       // 0x03
} PaneRecord;

// A pane block of the 'NTPG' file ('pan1', 'pic1' and 'wnd1'), read by the constructors
typedef struct PaneSpec {
    u8 unk_00[8];
    s16 x;           // 0x08
    s16 y;           // 0x0a
    s16 w;           // 0x0c
    s16 h;           // 0x0e
    u16 id;          // 0x10: index of the picture in the context table
    u8 count;        // 0x12: number of records
    u8 unk_13;
    PaneRecord records[1]; // 0x14: count records of 4 bytes
} PaneSpec;

// Table of 32-bit entries (the base at +4 of the table)
typedef struct PaneTable {
    u8 unk_00[4];
    u32 *base;       // 0x04
} PaneTable;

// Context passed to the constructors
typedef struct PaneCtx {
    void *source;    // 0x00: resource provider
    void *nameBlock; // 0x04: nap1 chunk
    void *textBlock; // 0x08: txp1 chunk
    PaneTable *table; // 0x0c
} PaneCtx;

// Picture of a window part (stride 8)
typedef struct PaneItem {
    u32 *source;              // 0x00: base + id of the table
    u8 kind;                  // 0x04
    u8 unk_05[3];
} PaneItem;

// One line of a text: its size, the offset of its first glyph and its length
typedef struct TextBoxLine {
    s16 width;
    s16 height;
    s16 offsetY;
    u16 length;
} TextBoxLine;

namespace ntmv {
namespace m2d {

// Class information of the panes for checks at run time: a link to the one of the parent class
struct PaneClassInfo {
    PaneClassInfo(const PaneClassInfo *parentInfo) : parent(parentInfo) {}

    const PaneClassInfo *parent;
};

class Pane {
public:
    static const PaneClassInfo classInfo;

    virtual const PaneClassInfo *getClassInfo() const;
    virtual void release(void *heap);                 // releases the children
    virtual void setOffset(void *ctx, s16 *pos); // moves the pane to its position plus pos
    virtual void visit(void *buffer);                 // draws the pane into the tile buffer

    /* 04 */ Pane *parent;
    /* 08 */ Pane **children;
    /* 0c */ s16 posX;
    /* 0e */ s16 posY;
    /* 10 */ s16 ofsX; // on the page, set by setOffset
    /* 12 */ s16 ofsY;
    /* 14 */ s16 sizeX;
    /* 16 */ s16 sizeY;
    /* 18 */ u16 childCount;
    /* 1a */ u16 childCapacity;
    /* 1c */ u8 flag1c;
}; // 0x20 bytes

class Picture : public Pane {
public:
    static const PaneClassInfo classInfo;

    virtual const PaneClassInfo *getClassInfo() const;
    virtual void visit(void *buffer);

    /* 20 */ u32 *source; // entry of the table
    /* 24 */ u8 kind;     // scale record (PaneScale_get)
}; // 0x28 bytes

// A filled rectangle with a frame that is made of one picture or of four
class Window : public Pane {
public:
    static const PaneClassInfo classInfo;

    virtual const PaneClassInfo *getClassInfo() const;
    virtual void release(void *heap);
    virtual void visit(void *buffer);
    virtual void drawContent(void *buffer, const s16 *ofs, const s16 *extents);
    virtual void drawSingleFrame(void *buffer, const s16 *ofs, const PaneItem *parts, const s16 *extents);
    virtual void drawQuadFrame(void *buffer, const s16 *ofs, const PaneItem *parts, const s16 *extents);

    /* 1e */ u16 fillColor;
    /* 20 */ PaneItem *items; // the frame parts
    /* 24 */ u8 itemCount;
}; // 0x28 bytes

class TextBox : public Pane {
public:
    static const PaneClassInfo classInfo;

    virtual const PaneClassInfo *getClassInfo() const;
    virtual void setOffset(void *ctx, s16 *pos);
    virtual void visit(void *buffer);

    /* 20 */ const u16 *text;
    /* 24 */ s16 contentWidth;  // of the widest line
    /* 26 */ s16 contentHeight; // of all lines with the gaps
    /* 28 */ u16 color;
    /* 2a */ s16 field2a;
    /* 2c */ u16 fontSize;      // DrawInfo_getFont picks one of three fonts by it
    /* 2e */ s16 lineGap;
    /* 30 */ s16 charSpacing;
    /* 34 */ TextBoxLine *lines;
    /* 38 */ u16 lineCount;
    /* 3a */ u8 align;
    /* 3c */ s16 marginLeft;
    /* 3e */ s16 marginRight;
    /* 40 */ s16 marginTop;
    /* 42 */ s16 marginBottom;
    /* 44 */ union {
        struct {
            u8 mode : 2;
            u8 reserved : 6;
        } flags;
        u8 lineAlign;
    };
}; // 0x48 bytes

}
}

using ntmv::m2d::Pane;
using ntmv::m2d::Picture;
using ntmv::m2d::TextBox;
using ntmv::m2d::Window;

// The vtables (the first slot is entry 2)
extern "C" void *_ZTVN4ntmv3m2d4PaneE[];
extern "C" void *_ZTVN4ntmv3m2d7PictureE[];
extern "C" void *_ZTVN4ntmv3m2d6WindowE[];
extern "C" void *_ZTVN4ntmv3m2d7TextBoxE[];

extern "C" {
// pane.cpp
Pane *Pane_init(Pane *self, const PaneSpec *spec, const PaneCtx *ctx); // for the derived classes
void Pane_allocChildren(Pane *self, void *owner, s32 capacity);
void Pane_appendChild(Pane *self, Pane *child);
void Pane_setOffsetTree(Pane *self, void *ctx, s16 *pos);
void Pane_visitTree(Pane *self, void *buffer);

Picture *Picture_init(Picture *self, const PaneSpec *spec, const PaneCtx *ctx);
Window *Window_init(Window *self, void *owner, const PaneSpec *spec, const PaneCtx *ctx);
TextBox *TextBox_init(TextBox *self, const void *spec, const PaneCtx *ctx);
}
Pane *Pane_initFromSpec(Pane *self, const PaneSpec *spec, void *ctx);

#endif
