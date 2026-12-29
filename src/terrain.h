#ifndef TERRAIN_H
#define TERRAIN_H

#include "types.h"

typedef struct {
    Mesh mesh;
    Model model;
    float baseWorldZ;
    float renderZ;
    bool initialized;
} TerrainChunk;

typedef struct {
    TerrainChunk chunks[TERRAIN_CHUNKS];
    float lastWorldOffsetZ;
    Shader shader;
    bool hasShader;
} HimalayanTerrain;

HimalayanTerrain TerrainInit(Shader terrainShader, bool useShader);
void TerrainUpdate(HimalayanTerrain *t, float worldOffsetZ);
void TerrainDraw(const HimalayanTerrain *t);
void TerrainUnload(HimalayanTerrain *t);
float TerrainSampleHeight(float worldX, float worldZ);

#endif
