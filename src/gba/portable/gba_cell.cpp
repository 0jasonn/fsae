#include "engine/bg_buff.h"
#include "engine/functions.h"
#include "engine/map_state.h"
#include "game/map.h"
#include "game/shikake.h"
#include "knife/comm/singleplay_movepartner.h"

// C++ version of the map lookups of src/gba/gba_cell.s (0x02083c74 to 0x02083e7c) for the portable build. Same behaviour as the
// assembly, not the same bytes.
//
// Every lookup comes in four forms: for a cell index, for a world position, for the position of an entity and for a position
// relative to an entity. The layer is always the one of the entity or an Entity.layer value. Three things can be asked:
//   cell kind       what the cell is, independent of its picture
//   act tile        the kind of ground, from the table data_02171e10 by cell kind
//   collision data  the collision byte of the cell, 0 is free

#define TILE_FLIP_BIT 0x8000 // highest bit of a screen entry, not part of the number
#define KIND_DIRECT 0x4000   // the value is already the result, there is no table entry for it

// The maps of each layer (layer >> 14), for the assembly that is left. The C++ uses getLayerMap.
const LayerCellMap layerCellMaps[4] = {
    {bgBuffLayer1.screen, bgBuffLayer1.cellMap},
    {bgBuffLayer1.screen, bgBuffLayer1.cellMap},
    {bgBuffLayer2.screen, bgBuffLayer2.cellMap},
    {bgBuffLayer1.screen, bgBuffLayer1.cellMap},
};
const u8 *const layerCollisionMaps[4] = {bgBuffLayer1.attr, bgBuffLayer1.attr, bgBuffLayer2.attr, bgBuffLayer1.attr};

// Map of a layer: layer 0x8000 has its own, all others share the first one.
static const BG_BUFF_ *getLayerMap(u16 layer) {
    return layer >> 14 == 2 ? &bgBuffLayer2 : &bgBuffLayer1;
}

// Cell index of a world position. The map repeats every 64 cells, also to the left and above.
static int getCellAt(int x, int y) {
    return ((x - mapState.originX) >> 4 & 0x3f) | ((y - mapState.originY) >> 4 & 0x3f) << 6;
}

// Kind of a cell that shows this screen entry. Values from KIND_DIRECT on are returned as they are. Used by shikake_bigblock.
u16 GetCellKindForTileIndex(u16 tile, u16 layer) {
    return tile < KIND_DIRECT ? getLayerMap(layer)->cellMap[tile] : tile;
}

// Kind of a cell.
u16 GetCellKind(u16 cell, u16 layer) {
    return GetCellKindForTileIndex(getLayerMap(layer)->screen[cell] & (u16)~TILE_FLIP_BIT, layer);
}

int GetCellKindAtWorldCoords(int x, int y, u16 layer) {
    return GetCellKind(getCellAt(x, y), layer);
}

int GetCellKindRelativeToEntity(Entity *e, int dx, int dy) {
    return GetCellKindAtWorldCoords(e->x.HALF.HI + dx, e->y.HALF.HI + dy, e->layer);
}

u16 GetCellKindAtEntity(Entity *e) {
    return GetCellKindRelativeToEntity(e, 0, 0);
}

// Act tile of a cell kind. Kinds with KIND_DIRECT are their own act tile.
u16 GetActTileForCellKind(int kind) {
    return kind & KIND_DIRECT ? kind : data_02171e10[kind];
}

int GetActTile(u16 cell, u16 layer) {
    return GetActTileForCellKind(GetCellKind(cell, layer));
}

int GetActTileAtWorldCoords(s16 x, s16 y, u16 layer) {
    return GetActTile(getCellAt(x, y), layer);
}

int GetActTileRelativeToEntity(Entity *e, s16 dx, s16 dy) {
    return GetActTileAtWorldCoords(e->x.HALF.HI + dx, e->y.HALF.HI + dy, e->layer);
}

int GetActTileAtEntity(Entity *e) {
    return GetActTileRelativeToEntity(e, 0, 0);
}

int GetCollisionData(u16 cell, u16 layer) {
    return getLayerMap(layer)->attr[cell];
}

u8 GetCollisionDataAtWorldCoords(s16 x, s16 y, u16 layer) {
    return GetCollisionData(getCellAt(x, y), layer);
}

u8 GetCollisionDataRelativeToEntity(Entity *e, int dx, int dy) {
    return GetCollisionDataAtWorldCoords(e->x.HALF.HI + dx, e->y.HALF.HI + dy, e->layer);
}

int GetCollisionDataAtEntity(Entity *e) {
    return GetCollisionDataRelativeToEntity(e, 0, 0);
}
