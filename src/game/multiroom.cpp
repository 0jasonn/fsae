#include "actor/object/multiroom.h"

// Loads a room (demos and frame select): places the scroll window around mapState.target, loads the map and its BG
// animation and builds the cell index tables of both layers.
void MultiRoomInit(u16 room) {
    Entity *target;
    s16 targetX;
    s16 targetY;
    u16 *layerCells;
    u16 *layerCells2;
    s16 i;
    u16 cellIndex;

    mapState.offsetX = 0;
    mapState.offsetY = 0;
    target = mapState.target;
    targetX = target->x.HALF.HI;
    targetY = target->y.HALF.HI;
    mapState.unk_14 = 0;
    mapState.spawnLayer = 0xe;
    target->layer = 0xe;
    mapState.limitX = 0x3f0;
    mapState.limitY = 0x3f0;
    mapState.originX = 0;
    mapState.originY = 0;
    mapState.startX = targetX;
    mapState.startY = targetY;
    if (targetX < 0x80) {
        mapState.scrollX = 0;
    } else if (mapState.limitX - 0x80 < targetX) {
        mapState.scrollX = mapState.limitX - 0x100;
    } else {
        mapState.scrollX = targetX - 0x80;
    }
    if (targetY < 0x60) {
        mapState.scrollY = 0;
    } else if (mapState.limitY - 0x60 < targetY) {
        mapState.scrollY = mapState.limitY - 0xc0;
    } else {
        mapState.scrollY = targetY - 0x60;
    }

    MemClearFast(triangleTable, 0x800);
    layerCells = bgBuffLayer1.cellMap;
    MIi_CpuClear16(0xffff, layerCells, 0x1000);
    layerCells2 = bgBuffLayer2.cellMap;
    layerCells[0] = 0;
    MIi_CpuClear16(0xffff, layerCells2, 0x1000);
    layerCells2[0] = 0;
    MapLoad((u32 *)multiRoom_maps[room], 1);
    DataLoad(0x1e);
    bg2StSet();
    if (multiRoom_bgAnms[room] != 0) {
        BgAnmInit((u16 *)multiRoom_bgAnms[room]);
    }

    for (i = 0; i < 0x800; i++) {
        cellIndex = *layerCells;
        if (cellIndex < 0x800) {
            bgBuffLayer1.cellIndex[cellIndex] = i;
        }
        layerCells++;
    }
    for (i = 0; i < 0x800; i++) {
        cellIndex = *layerCells2;
        if (cellIndex < 0x800) {
            bgBuffLayer2.cellIndex[cellIndex] = i;
        }
        layerCells2++;
    }

    bgBuffLayer2.disp->scrollX = mapState.offsetX + mapState.scrollX - mapState.originX;
    bgBuffLayer1.disp->scrollX = bgBuffLayer2.disp->scrollX;
    bgBuffLayer2.disp->scrollY = mapState.offsetY + mapState.scrollY - mapState.originY;
    bgBuffLayer1.disp->scrollY = bgBuffLayer2.disp->scrollY;
}
