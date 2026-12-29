#include "terrain.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

static float Hash2D(int ix, int iz) {
    int n = ix * 374761393 + iz * 668265263;
    n = (n ^ (n >> 13)) * 1274126177;
    n = n ^ (n >> 16);
    return (float)(n & 0x7fffffff) / 2147483647.0f;
}

static float ValueNoise2D(float x, float z) {
    int ix = (int)floorf(x);
    int iz = (int)floorf(z);
    float fx = x - (float)ix;
    float fz = z - (float)iz;
    float u = fx * fx * (3.0f - 2.0f * fx);
    float v = fz * fz * (3.0f - 2.0f * fz);

    float a = Hash2D(ix, iz);
    float b = Hash2D(ix + 1, iz);
    float c = Hash2D(ix, iz + 1);
    float d = Hash2D(ix + 1, iz + 1);

    return Lerp(Lerp(a, b, u), Lerp(c, d, u), v);
}

static float RidgedFBM(float x, float z) {
    float sum = 0.0f;
    float amp = 0.56f;
    float freq = 1.0f;
    float weight = 1.0f;

    for (int i = 0; i < 4; i++) {
        float n = ValueNoise2D(x * freq, z * freq);
        float ridge = 1.0f - fabsf(n * 2.0f - 1.0f);
        ridge = ridge * ridge * weight;
        weight = Clamp(ridge * 1.85f, 0.2f, 1.0f);
        sum += ridge * amp;
        freq *= 2.12f;
        amp *= 0.48f;
    }
    return sum;
}

static float ValleyCenterX(float worldZ) {
    return sinf(worldZ * 0.0052f) * 34.0f + cosf(worldZ * 0.0021f) * 18.0f;
}

float TerrainSampleHeight(float worldX, float worldZ) {
    float vx = ValleyCenterX(worldZ);
    float distValley = fabsf(worldX - vx);

    float warpX = (ValueNoise2D(worldX * 0.006f + 11.3f, worldZ * 0.006f - 4.7f) - 0.5f) * 38.0f;
    float warpZ = (ValueNoise2D(worldX * 0.006f - 8.1f, worldZ * 0.006f + 19.2f) - 0.5f) * 38.0f;

    float majorRidge = RidgedFBM((worldX + warpX) * 0.0068f, (worldZ + warpZ) * 0.0068f);
    float detailRidge = RidgedFBM(worldX * 0.022f + 5.1f, worldZ * 0.022f - 3.4f);

    float corridorMask = Clamp((distValley - 36.0f) / 145.0f, 0.0f, 1.0f);
    corridorMask = corridorMask * corridorMask * (3.0f - 2.0f * corridorMask);

    float outerRange = Clamp((distValley - 115.0f) / 210.0f, 0.0f, 1.0f);
    float peakHeight = (majorRidge * 128.0f + detailRidge * 26.0f) * (0.14f + corridorMask * 1.18f + outerRange * 0.65f);

    float h = -28.0f + peakHeight;
    if (distValley < 24.0f) {
        float riverT = Clamp(1.0f - distValley / 24.0f, 0.0f, 1.0f);
        h = Lerp(h, -29.5f, riverT * riverT * 0.88f);
    }
    return h;
}

static float GridColumnX(int ix) {
    float u = ((float)ix / (float)(TERRAIN_GRID_X - 1)) * 2.0f - 1.0f;
    float sign = (u < 0.0f) ? -1.0f : 1.0f;
    float mag = fabsf(u);
    float shaped = Lerp(mag, mag * mag, 0.42f);
    return sign * shaped * (TERRAIN_WIDTH * 0.5f);
}

static Color ComputeVertexColor(float worldX, float worldZ, float y, float ny) {
    float vx = ValleyCenterX(worldZ);
    float distValley = fabsf(worldX - vx);

    if (y < -27.2f && distValley < 22.0f) {
        return (Color){ 36, 98, 128, 255 };
    }

    float nVar = ValueNoise2D(worldX * 0.045f, worldZ * 0.045f);
    float snowHeight = 14.0f + (nVar - 0.5f) * 18.0f;
    float slopeSnow = Clamp((ny - 0.56f) / 0.26f, 0.0f, 1.0f);
    float altSnow = Clamp((y - snowHeight) / 28.0f, 0.0f, 1.0f);
    float glacierBasin = Clamp((ny - 0.80f) * 4.0f, 0.0f, 1.0f) * Clamp((y + 4.0f) / 20.0f, 0.0f, 1.0f);
    float snowFactor = Clamp(altSnow * slopeSnow + glacierBasin * 0.85f, 0.0f, 1.0f);

    Vector3 valleyCol = { 54.0f, 64.0f, 66.0f };
    Vector3 graniteCol = { 58.0f + nVar * 26.0f, 63.0f + nVar * 26.0f, 74.0f + nVar * 28.0f };
    Vector3 snowCol = { 236.0f + nVar * 16.0f, 242.0f + nVar * 12.0f, 250.0f + nVar * 5.0f };

    float rockBlend = Clamp((y + 24.0f) / 26.0f, 0.0f, 1.0f);
    Vector3 base = Vector3Lerp(valleyCol, graniteCol, rockBlend);
    Vector3 col = Vector3Lerp(base, snowCol, snowFactor);

    return (Color){
        (unsigned char)Clamp(col.x, 0.0f, 255.0f),
        (unsigned char)Clamp(col.y, 0.0f, 255.0f),
        (unsigned char)Clamp(col.z, 0.0f, 255.0f),
        255
    };
}

static void PopulateChunkMesh(TerrainChunk *chunk, float baseWorldZ, bool upload) {
    chunk->baseWorldZ = baseWorldZ;
    int gx = TERRAIN_GRID_X;
    int gz = TERRAIN_GRID_Z;
    float stepZ = TERRAIN_CHUNK_LEN / (float)(gz - 1);

    for (int iz = 0; iz < gz; iz++) {
        float localZ = -(float)iz * stepZ;
        float worldZ = baseWorldZ + localZ;
        for (int ix = 0; ix < gx; ix++) {
            int idx = iz * gx + ix;
            float x = GridColumnX(ix);
            float y = TerrainSampleHeight(x, worldZ);

            float hL = TerrainSampleHeight(x - 3.5f, worldZ);
            float hR = TerrainSampleHeight(x + 3.5f, worldZ);
            float hD = TerrainSampleHeight(x, worldZ - 3.5f);
            float hU = TerrainSampleHeight(x, worldZ + 3.5f);
            Vector3 n = Vector3Normalize((Vector3){ hL - hR, 7.0f, hD - hU });

            chunk->mesh.vertices[idx * 3 + 0] = x;
            chunk->mesh.vertices[idx * 3 + 1] = y;
            chunk->mesh.vertices[idx * 3 + 2] = localZ;

            chunk->mesh.normals[idx * 3 + 0] = n.x;
            chunk->mesh.normals[idx * 3 + 1] = n.y;
            chunk->mesh.normals[idx * 3 + 2] = n.z;

            chunk->mesh.texcoords[idx * 2 + 0] = (float)ix / (float)(gx - 1);
            chunk->mesh.texcoords[idx * 2 + 1] = (float)iz / (float)(gz - 1);

            Color c = ComputeVertexColor(x, worldZ, y, n.y);
            chunk->mesh.colors[idx * 4 + 0] = c.r;
            chunk->mesh.colors[idx * 4 + 1] = c.g;
            chunk->mesh.colors[idx * 4 + 2] = c.b;
            chunk->mesh.colors[idx * 4 + 3] = c.a;
        }
    }

    if (upload) {
        int vCount = gx * gz;
        UpdateMeshBuffer(chunk->mesh, 0, chunk->mesh.vertices, vCount * 3 * (int)sizeof(float), 0);
        UpdateMeshBuffer(chunk->mesh, 2, chunk->mesh.normals, vCount * 3 * (int)sizeof(float), 0);
        UpdateMeshBuffer(chunk->mesh, 3, chunk->mesh.colors, vCount * 4 * (int)sizeof(unsigned char), 0);
    }
}

static void CreateChunk(TerrainChunk *chunk, float baseWorldZ, Shader shader, bool useShader) {
    int gx = TERRAIN_GRID_X;
    int gz = TERRAIN_GRID_Z;
    int vCount = gx * gz;
    int tCount = (gx - 1) * (gz - 1) * 2;

    Mesh m = { 0 };
    m.vertexCount = vCount;
    m.triangleCount = tCount;
    m.vertices = (float *)RL_CALLOC((size_t)(vCount * 3), sizeof(float));
    m.normals = (float *)RL_CALLOC((size_t)(vCount * 3), sizeof(float));
    m.texcoords = (float *)RL_CALLOC((size_t)(vCount * 2), sizeof(float));
    m.colors = (unsigned char *)RL_CALLOC((size_t)(vCount * 4), sizeof(unsigned char));
    m.indices = (unsigned short *)RL_CALLOC((size_t)(tCount * 3), sizeof(unsigned short));

    int k = 0;
    for (int iz = 0; iz < gz - 1; iz++) {
        for (int ix = 0; ix < gx - 1; ix++) {
            unsigned short a = (unsigned short)(iz * gx + ix);
            unsigned short b = (unsigned short)(iz * gx + ix + 1);
            unsigned short c = (unsigned short)((iz + 1) * gx + ix);
            unsigned short d = (unsigned short)((iz + 1) * gx + ix + 1);

            m.indices[k++] = a;
            m.indices[k++] = b;
            m.indices[k++] = c;
            m.indices[k++] = b;
            m.indices[k++] = d;
            m.indices[k++] = c;
        }
    }

    chunk->mesh = m;
    PopulateChunkMesh(chunk, baseWorldZ, false);
    UploadMesh(&chunk->mesh, true);
    chunk->model = LoadModelFromMesh(chunk->mesh);
    if (useShader) {
        chunk->model.materials[0].shader = shader;
    }
    chunk->renderZ = baseWorldZ;
    chunk->initialized = true;
}

HimalayanTerrain TerrainInit(Shader terrainShader, bool useShader) {
    HimalayanTerrain t = { 0 };
    t.shader = terrainShader;
    t.hasShader = useShader;
    t.lastWorldOffsetZ = 0.0f;

    for (int i = 0; i < TERRAIN_CHUNKS; i++) {
        float baseZ = 94.0f - (float)i * TERRAIN_CHUNK_LEN;
        CreateChunk(&t.chunks[i], baseZ, terrainShader, useShader);
    }
    return t;
}

void TerrainUpdate(HimalayanTerrain *t, float worldOffsetZ) {
    t->lastWorldOffsetZ = worldOffsetZ;

    float minBaseZ = t->chunks[0].baseWorldZ;
    for (int i = 1; i < TERRAIN_CHUNKS; i++) {
        if (t->chunks[i].baseWorldZ < minBaseZ) {
            minBaseZ = t->chunks[i].baseWorldZ;
        }
    }

    for (int i = 0; i < TERRAIN_CHUNKS; i++) {
        TerrainChunk *c = &t->chunks[i];
        c->renderZ = c->baseWorldZ + worldOffsetZ;
        if (c->renderZ - TERRAIN_CHUNK_LEN > 96.0f) {
            minBaseZ -= TERRAIN_CHUNK_LEN;
            PopulateChunkMesh(c, minBaseZ, true);
            c->renderZ = c->baseWorldZ + worldOffsetZ;
        }
    }
}

void TerrainDraw(const HimalayanTerrain *t) {
    for (int i = 0; i < TERRAIN_CHUNKS; i++) {
        const TerrainChunk *c = &t->chunks[i];
        if (!c->initialized) continue;
        DrawModel(c->model, (Vector3){ 0.0f, 0.0f, c->renderZ }, 1.0f, WHITE);
    }
}

void TerrainUnload(HimalayanTerrain *t) {
    for (int i = 0; i < TERRAIN_CHUNKS; i++) {
        if (t->chunks[i].initialized) {
            UnloadModel(t->chunks[i].model);
            t->chunks[i].initialized = false;
        }
    }
}
