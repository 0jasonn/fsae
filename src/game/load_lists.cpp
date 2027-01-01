#include "game/load_lists.h"
#include "engine/bg_map_screen.h"
#include "engine/cockpit_state.h"

// The load lists of the scenes: palette lists read by CgLoad, data lists read by DataLoad, and their tables.

// Palette load lists, named by their first index in cgLoadLists
static const CgLoadEntry cgLoadList5[] = {{0x003e, 0x10, 0x00}};
static const CgLoadEntry cgLoadList50[] = {{0x008d, 0x00, 0x00}};
static const CgLoadEntry cgLoadList54[] = {{0x0026, 0x1c, 0x02}};
static const CgLoadEntry cgLoadList44[] = {{0x0074, 0x00, 0x00}};
static const CgLoadEntry cgLoadList21[] = {
    {0x0038, 0x00, 0x84},
    {0x0037, 0x04, 0x01},
};
static const CgLoadEntry cgLoadList2[] = {
    {0x0001, 0x10, 0x80},
    {0x0002, 0x10, 0x85},
    {0x0000, 0x17, 0x04},
    {0x0003, 0x1f, 0x01},
};
static const CgLoadEntry cgLoadList35[] = {
    {0x0041, 0x00, 0x80},
    {0x0042, 0x10, 0x80},
    {0x0000, 0x17, 0x84},
    {0x062e, 0x1b, 0x81},
    {0x162e, 0x1c, 0x01},
};
static const CgLoadEntry cgLoadList52[] = {
    {0x0043, 0x00, 0x80},
    {0x0042, 0x10, 0x80},
    {0x0000, 0x17, 0x84},
    {0x062e, 0x1b, 0x81},
    {0x162e, 0x1c, 0x01},
};
static const CgLoadEntry cgLoadList13[] = {
    {0x0072, 0x00, 0x80},
    {0x0040, 0x10, 0x00},
};
static const CgLoadEntry cgLoadList43[] = {{0x0073, 0x00, 0x00}};
static const CgLoadEntry cgLoadList45[] = {{0x0075, 0x00, 0x00}};
static const CgLoadEntry cgLoadList15[] = {
    {0x0033, 0x00, 0x80},
    {0x0032, 0x10, 0x00},
};
static const CgLoadEntry cgLoadList12[] = {
    {0x0001, 0x00, 0x84},
    {0x0031, 0x04, 0x02},
};
static const CgLoadEntry cgLoadList8[] = {{0x0002, 0x10, 0x05}};
static const CgLoadEntry cgLoadList23[] = {
    {0x0039, 0x00, 0x80},
    {0x0001, 0x10, 0x80},
    {0x0002, 0x10, 0x84},
    {0x0000, 0x17, 0x84},
    {0x0a3d, 0x15, 0x81},
    {0x0023, 0x1d, 0x81},
    {0x0024, 0x1e, 0x81},
    {0x0047, 0x14, 0x81},
    {0x0025, 0x1f, 0x01},
};
static const CgLoadEntry cgLoadList17[] = {
    {0x002e, 0x00, 0x8c},
    {0x002f, 0x10, 0x8c},
    {0x0000, 0x17, 0x81},
    {0x0030, 0x1c, 0x04},
};
static const CgLoadEntry cgLoadList1[] = {{0x0006, 0x04, 0x01}};
static const CgLoadEntry cgLoadList34[] = {{0x0025, 0x1c, 0x02}};

// Data load lists, named by their first index in dataLoadLists
static const DataLoadEntry dataLoadList4[] = {
    {0x8a0001f6, 0x06008000, 0},
    {0x0a0001f7, 0x06000000, 0},
};
static const CgLoadEntry cgLoadList0[] = {
    {0x0001, 0x00, 0x84},
    {0x0001, 0x10, 0x04},
};
static const CgLoadEntry cgLoadList46[] = {{0x0000, 0x17, 0x04}};
static const CgLoadEntry cgLoadList27[] = {{0x0022, 0x1f, 0x01}};
static const CgLoadEntry cgLoadList25[] = {{0x0062, 0x00, 0x00}};
static const CgLoadEntry cgLoadList11[] = {{0x0072, 0x00, 0x00}};
static const CgLoadEntry cgLoadList10[] = {{0x0060, 0x00, 0x00}};
static const CgLoadEntry cgLoadList26[] = {{0x0063, 0x00, 0x00}};
static const CgLoadEntry cgLoadList14[] = {{0x001e, 0x1f, 0x01}};
static const CgLoadEntry cgLoadList37[] = {{0x0064, 0x00, 0x00}};
static const CgLoadEntry cgLoadList31[] = {{0x0067, 0x00, 0x00}};
static const CgLoadEntry cgLoadList30[] = {{0x0065, 0x00, 0x00}};
static const CgLoadEntry cgLoadList38[] = {{0x0871, 0x08, 0x01}};
static const CgLoadEntry cgLoadList33[] = {{0x0024, 0x1c, 0x02}};
static const CgLoadEntry cgLoadList20[] = {
    {0x002c, 0x00, 0x80},
    {0x0002, 0x10, 0x85},
    {0x002d, 0x14, 0x88},
    {0x0c01, 0x11, 0x81},
    {0x0000, 0x1c, 0x04},
};
static const CgLoadEntry cgLoadList42[] = {{0x008b, 0x00, 0x00}};
static const CgLoadEntry cgLoadList29[] = {{0x0068, 0x00, 0x00}};
static const CgLoadEntry cgLoadList32[] = {{0x0023, 0x1c, 0x02}};
static const CgLoadEntry cgLoadList28[] = {{0x0066, 0x00, 0x00}};
static const CgLoadEntry cgLoadList36[] = {{0x002e, 0x1b, 0x03}};
static const DataLoadEntry dataLoadList13[] = {
    {0x8a0000a7, 0x06401000, 0},
    {0x8a0000a8, 0x06402000, 0},
    {0x8a0000a9, 0x06403400, 0},
    {0x0a0000b0, 0x06404000, 0},
};
static const CgLoadEntry cgLoadList49[] = {{0x008c, 0x00, 0x00}};
static const CgLoadEntry cgLoadList51[] = {{0x0077, 0x00, 0x00}};
static const CgLoadEntry cgLoadList55[] = {{0x0027, 0x1c, 0x02}};
static const DataLoadEntry dataLoadList0[] = {{0x0a000099, 0x06400000, 0}};
static const DataLoadEntry dataLoadList5[] = {
    {0x8a0001b4, 0x06000400, 0},
    {0x0a0001b5, (u32)hudTileMap[1], 0},
};
static const CgLoadEntry cgLoadList56[] = {{0x0028, 0x1c, 0x02}};
static const CgLoadEntry cgLoadList47[] = {{0x0076, 0x00, 0x00}};
static const DataLoadEntry dataLoadList6[] = {
    {0x8a00100c, 0x06400000, 0},
    {0x0d000000, 0, 0},
};
static const CgLoadEntry cgLoadList48[] = {{0x0084, 0x00, 0x00}};
static const DataLoadEntry dataLoadList31[] = {{0x0a0000b6, 0x06405c00, 0}};
static const DataLoadEntry dataLoadList14[] = {
    {0x8a0000aa, 0x06401000, 0},
    {0x8a0000a8, 0x06402000, 0},
    {0x8a0000ab, 0x06403400, 0},
    {0x0a0000b0, 0x06404000, 0},
};
static const CgLoadEntry cgLoadList53[] = {
    {0x0044, 0x00, 0x80},
    {0x0042, 0x10, 0x80},
    {0x0000, 0x17, 0x84},
    {0x062e, 0x1b, 0x81},
    {0x162e, 0x1c, 0x01},
};
static const DataLoadEntry dataLoadList33[] = {{0x0a0000b7, 0x06405c00, 0}};
static const DataLoadEntry dataLoadList9[] = {
    {0x8a0000b4, 0x06406000, 0},
    {0x0a001000, 0x06407f40, 0},
};
static const DataLoadEntry dataLoadList1[] = {{0x0a00009c, 0x06014000, 0}};
static const DataLoadEntry dataLoadList12[] = {
    {0x8a0001ea, 0x06000000, 0},
    {0x8a0001eb, 0x0600e000, 0},
    {0x8a0001ec, 0x0600e800, 0},
    {0x8a0001ed, 0x0600f000, 0},
    {0x8a0001ef, 0x06400000, 0},
    {0x8a001010, 0x06402c00, 0},
    {0x8a00100f, 0x06402000, 0},
    {0x8a0000b4, 0x06406000, 0},
    {0x8a001001, 0x06407000, 0},
    {0x8a0000b0, 0x06404600, 0},
    {0x0a0001ee, 0x06404800, 0},
};
static const DataLoadEntry dataLoadList16[] = {
    {0x8a0000a2, 0x06405600, 0},
    {0x8a0000b5, 0x06405e80, 0},
    {0x8a0000b4, 0x06406000, 0},
    {0x8a001000, 0x06407f40, 0},
    {0x0d000000, 0, 0},
};
static const DataLoadEntry dataLoadList8[] = {{0x0a0001e8, 0x06405400, 0}};
static const CgLoadEntry cgLoadList9[] = {{0x000c, 0x16, 0x01}};
static const CgLoadEntry cgLoadList39[] = {{0x0071, 0x00, 0x00}};
static const CgLoadEntry cgLoadList24[] = {{0x0061, 0x00, 0x00}};
static const CgLoadEntry cgLoadList3[] = {{0x0035, 0x00, 0x00}};
static const DataLoadEntry dataLoadList41[] = {
    {0x8a0001f4, 0x06000000, 0},
    {0x8a0001eb, 0x0600e000, 0},
    {0x8a0001ec, 0x0600e800, 0},
    {0x8a0001f5, 0x0600f000, 0},
    {0x8a0001ef, 0x06400000, 0},
    {0x8a001010, 0x06402c00, 0},
    {0x8a0001f0, 0x06400000, 0},
    {0x8a00100f, 0x06402000, 0},
    {0x8a0000b4, 0x06406000, 0},
    {0x8a001001, 0x06407000, 0},
    {0x8a0000b0, 0x06404600, 0},
    {0x0a0001ee, 0x06404800, 0},
};
static const DataLoadEntry dataLoadList40[] = {
    {0x8a0001f2, 0x06000000, 0},
    {0x8a0001eb, 0x0600e000, 0},
    {0x8a0001ec, 0x0600e800, 0},
    {0x8a0001f3, 0x0600f000, 0},
    {0x8a0001ef, 0x06400000, 0},
    {0x8a001010, 0x06402c00, 0},
    {0x8a0001f1, 0x06400000, 0},
    {0x8a00100f, 0x06402000, 0},
    {0x8a0000b4, 0x06406000, 0},
    {0x8a001001, 0x06407000, 0},
    {0x8a0000b0, 0x06404600, 0},
    {0x0a0001ee, 0x06404800, 0},
};
static const DataLoadEntry dataLoadList3[] = {
    {0x8a00100e, 0x0601d000, 0},
    {0x8a0001e9, 0x06001000, 0},
    {0x8a00100c, 0x06400000, 0},
    {0x0a00100d, 0x06400000, 0},
};
static const DataLoadEntry dataLoadList29[] = {{0x0a0000ba, 0x06013f00, 0}};
static const DataLoadEntry dataLoadList32[] = {{0x0a0000b8, 0x06405c00, 0}};
static const CgLoadEntry cgLoadList6[] = {
    {0x0008, 0x1b, 0x81},
    {0x0009, 0x1c, 0x81},
    {0x000a, 0x1d, 0x01},
};
static const DataLoadEntry dataLoadList15[] = {
    {0x8a0000ac, 0x06401000, 0},
    {0x8a0000a8, 0x06402000, 0},
    {0x8a0000ad, 0x06403400, 0},
    {0x0a0000b0, 0x06404000, 0},
};
static const DataLoadEntry dataLoadList34[] = {{0x0a0000b9, 0x06405c00, 0}};
static const DataLoadEntry dataLoadList27[] = {
    {0x8a0001d3, 0x06009000, 0},
    {0x8a00100a, 0x06403000, 0},
    {0x8a0001ee, 0x06404000, 0},
    {0x0a0001d4, 0x06001000, 0},
};
static const DataLoadEntry dataLoadList17[] = {{0x0d000000, 0, 0}};
static const CgLoadEntry cgLoadList4[] = {{0x0002, 0x00, 0x05}};
static const DataLoadEntry dataLoadList28[] = {{0x0a0001ee, 0x06407000, 0}};
static const DataLoadEntry dataLoadList42[] = {
    {0x8a0000a7, 0x06401000, 0},
    {0x8a0000a8, 0x06402000, 0},
    {0x8a0000a9, 0x06403400, 0},
    {0x8a0000b0, 0x06404000, 0},
    {0x0a0000ae, 0x06404600, 0},
};
static const DataLoadEntry dataLoadList21[] = {
    {0x8a0001ee, 0x06401c00, 0},
    {0x0a0001b3, 0x06406000, 0},
};
static const DataLoadEntry dataLoadList30[] = {{0x0a0000bb, 0x06013f00, 0}};
static const DataLoadEntry dataLoadList35[] = {
    {0x8a0001d5, 0x06008000, 0},
    {0x8a0001d6, 0x0600a000, 0},
    {0x8a0001d7, 0x0600c000, 0},
    {0x8a0001d8, 0x0600e000, 0},
    {0x8a0001df, 0x06401000, 0},
    {0x8a00100b, 0x06401a00, 0},
    {0x8a0000b1, 0x06403000, 0},
    {0x0a0000b4, 0x06406000, 0},
};
static const DataLoadEntry dataLoadList36[] = {
    {0x8a0001d9, 0x06003000, 0},
    {0x0a0001dc, 0x06002000, 0},
};
static const DataLoadEntry dataLoadList38[] = {
    {0x8a0001db, 0x06003000, 0},
    {0x0a0001de, 0x06002000, 0},
};

// Data load list 2: irq.cpp replaces the destination of its first entry by a buffer for the virtual screen
DataLoadEntry virtualScreenLoadList[] = {
    {0x8a0001e0, 0x06004000, 0},
    {0x8a0001e1, 0x06018000, 0},
    {0x8a0001e2, 0x06003000, 0},
    {0x8a0001e3, 0x06002000, 0},
    {0x8a0001e4, 0x06001000, 0},
    {0x8a0001e5, 0x06402c00, 0},
    {0x8a0001e7, 0x06405000, 0},
    {0x8a0001e8, 0x06405400, 0},
    {0x8a0000af, 0x06405800, 0},
    {0x8a0000b4, 0x06406000, 0},
    {0x8a001011, 0x06407000, 0},
    {0x0d000000, 0, 0},
};

// Data load list 20: the BG and OBJ graphics loaded into the work buffers and VRAM. The work buffer addresses are set
// by the static initializer.
DataLoadEntry resourceBufferTable[25] = {
    {0x8a0001bf, 0x06008000, 0},
    {0x8a0001c0, 0x06000000, 0},
    {0x8a0001c1, 0x06001000, 0},
    {0x8a0001c2, 0x06002000, 0},
    {0x8a0001c3, 0x06003000, 0},
    {0x8a0001bf, 0x06010000, 0},
    {0x8a001007, 0x0600d800, 0},
    {0x8a001007, 0x06015800, 0},
    {0x8a0001d1, (u32)data_02150fa0 + 0x800, 0},
    {0x8a0001d2, (u32)data_02150fa0 + 0x4800, 0},
    {0x8a0001cd, (u32)data_02140fa0 + 0x800, 0},
    {0x8a0001ce, (u32)data_02140fa0 + 0x4800, 0},
    {0x8a0001cf, (u32)data_02148fa0 + 0x4800, 0},
    {0x8a0001cc, (u32)data_02148fa0 + 0x2800, 0},
    {0x8a001003, (u32)data_02140fa0, 0},
    {0x8a001004, (u32)data_02140fa0 + 0x4000, 0},
    {0x8a001005, (u32)data_02148fa0, 0},
    {0x8a001006, (u32)data_02148fa0 + 0x4000, 0},
    {0x8a001002, (u32)data_02148fa0 + 0x2000, 0},
    {0x8a001008, (u32)data_02150fa0, 0},
    {0x8a001009, (u32)data_02150fa0 + 0x4000, 0},
    {0x8a001001, 0x06401000, 0},
    {0x8a0001d0, 0x06400000, 0},
    {0x8a0001cb, 0x06401800, 0},
    {0x0a0001ca, 0x06404000, 0},
};
static const DataLoadEntry dataLoadList37[] = {
    {0x8a0001da, 0x06003000, 0},
    {0x0a0001dd, 0x06002000, 0},
};

// Data load lists by index (DataLoad)
const DataLoadEntry *dataLoadLists[] = {
    dataLoadList0, dataLoadList1, virtualScreenLoadList, dataLoadList3, dataLoadList4, dataLoadList5, dataLoadList6,
    NULL, dataLoadList8, dataLoadList9, dataLoadList0, dataLoadList0, dataLoadList12, dataLoadList13, dataLoadList14,
    dataLoadList15, dataLoadList16, dataLoadList17, dataLoadList0, dataLoadList0, resourceBufferTable, dataLoadList21,
    NULL, NULL, NULL, NULL, dataLoadList0, dataLoadList27, dataLoadList28, dataLoadList29, dataLoadList30,
    dataLoadList31, dataLoadList32, dataLoadList33, dataLoadList34, dataLoadList35, dataLoadList36, dataLoadList37,
    dataLoadList38, NULL, dataLoadList40, dataLoadList41, dataLoadList42,
};

// Palette load lists by index (CgLoad)
const CgLoadEntry *cgLoadLists[] = {
    cgLoadList0, cgLoadList1, cgLoadList2, cgLoadList3, cgLoadList4, cgLoadList5, cgLoadList6, NULL, cgLoadList8,
    cgLoadList9, cgLoadList10, cgLoadList11, cgLoadList12, cgLoadList13, cgLoadList14, cgLoadList15, NULL,
    cgLoadList17, NULL, NULL, cgLoadList20, cgLoadList21, NULL, cgLoadList23, cgLoadList24, cgLoadList25,
    cgLoadList26, cgLoadList27, cgLoadList28, cgLoadList29, cgLoadList30, cgLoadList31, cgLoadList32, cgLoadList33,
    cgLoadList34, cgLoadList35, cgLoadList36, cgLoadList37, cgLoadList38, cgLoadList39, NULL, NULL, cgLoadList42,
    cgLoadList43, cgLoadList44, cgLoadList45, cgLoadList46, cgLoadList47, cgLoadList48, cgLoadList49, cgLoadList50,
    cgLoadList51, cgLoadList52, cgLoadList53, cgLoadList54, cgLoadList55, cgLoadList56,
};
