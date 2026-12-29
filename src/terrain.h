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

