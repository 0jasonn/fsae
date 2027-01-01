#ifndef ENGINE_RECORD_INIT_H
#define ENGINE_RECORD_INIT_H

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"

// Two bytes per size class: [log2 of the height][log2 of the width] (rodata recordShapeTable)
typedef struct RecordShapeEntry {
    u8 shape;
    u8 size;
} RecordShapeEntry;

typedef struct RecordShapeTable {
    RecordShapeEntry entry[4][4];
} RecordShapeTable;

// The low half of the record's flag word that NNS_G2dCharCanvasInitForOBJ1D builds from the table
typedef struct RecordShapeBits {
    u32 shape : 8;
    u32 size : 8;
    u32 rest : 16;
} RecordShapeBits;

// src/engine/char_canvas_tables.cpp
extern const RecordShapeTable recordShapeTable;
extern const u32 obj_oamShapeTable[4][4];
extern const NNSG2dCharCanvasOps charCanvasVtblLine;
extern const NNSG2dCharCanvasOps charCanvasVtblContinuous;
extern const NNSG2dCharCanvasOps charCanvasVtbl1D;

extern "C" {
void NNS_G2dCharCanvasInitForOBJ1D(u8 *self, u32 a, u32 width, u32 height, u32 d);
void CharCanvas_InitCommon(u8 *self, u32 a, u32 b, u32 c, u32 d, u32 e, u32 f);
}

#endif
