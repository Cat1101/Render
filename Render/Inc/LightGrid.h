#pragma once
#include "StructuredBuffer.h"

struct TileData {
    UINT offset, count;
};

struct LightGrid {
    static constexpr UINT TileSize = 16;
    static constexpr UINT MaxLights = 128;
    UINT columns, rows, samples;
    StructuredBuffer<TileData> tiles;
    StructuredBuffer<UINT> indices;

    LightGrid(ID3D11Device* device, UINT width, UINT height, UINT samples)
        : columns((width + TileSize - 1) / TileSize), rows((height + TileSize - 1) / TileSize),
          samples(samples) {
        tiles.Initialize(device, columns * rows, true);
        indices.Initialize(device, size_t(columns) * rows * MaxLights, true);
    }
};
