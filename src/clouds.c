#include "clouds.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    Vector3 pos;
    float radius;
    float alpha;
    float distSq;
} RenderPuff;

static float CloudRand(float minV, float maxV) {
    return minV + ((float)GetRandomValue(0, 10000) / 10000.0f) * (maxV - minV);
}

static float CloudHash(int x, int y) {
    int n = x * 15731 + y * 789221 + 1376312589;
    n = (n << 13) ^ n;
    return 1.0f - (float)((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f;
}

static float CloudNoise(float x, float y) {
    int ix = (int)floorf(x);
    int iy = (int)floorf(y);
    float fx = x - (float)ix;
    float fy = y - (float)iy;
    float u = fx * fx * (3.0f - 2.0f * fx);
    float v = fy * fy * (3.0f - 2.0f * fy);
    float a = CloudHash(ix, iy) * 0.5f + 0.5f;
    float b = CloudHash(ix + 1, iy) * 0.5f + 0.5f;
    float c = CloudHash(ix, iy + 1) * 0.5f + 0.5f;
    float d = CloudHash(ix + 1, iy + 1) * 0.5f + 0.5f;
    return Lerp(Lerp(a, b, u), Lerp(c, d, u), v);
}

static Texture2D GenerateCloudPuffTexture(void) {
    const int size = 128;
    Color *pixels = (Color *)RL_CALLOC((size_t)(size * size), sizeof(Color));

    for (int y = 0; y < size; y++) {
        float ny = ((float)y / (float)(size - 1)) * 2.0f - 1.0f;
        for (int x = 0; x < size; x++) {
            float nx = ((float)x / (float)(size - 1)) * 2.0f - 1.0f;
            float dist = sqrtf(nx * nx + ny * ny);

            float fbm = CloudNoise(nx * 2.4f + 4.0f, ny * 2.4f + 4.0f) * 0.55f
                      + CloudNoise(nx * 5.2f + 9.0f, ny * 5.2f - 2.0f) * 0.30f
                      + CloudNoise(nx * 10.5f - 3.0f, ny * 10.5f + 7.0f) * 0.15f;

            float radial = Clamp(1.0f - dist, 0.0f, 1.0f);
            float billow = Clamp((radial * 1.15f + (fbm - 0.45f) * 0.48f), 0.0f, 1.0f);
            float alpha = billow * billow * Clamp((1.0f - dist) * 2.4f, 0.0f, 1.0f);

            float shade = Clamp(0.55f - ny * 0.35f + fbm * 0.25f, 0.0f, 1.0f);
            unsigned char s = (unsigned char)(shade * 255.0f);
            unsigned char a = (unsigned char)(Clamp(alpha, 0.0f, 1.0f) * 255.0f);
            pixels[y * size + x] = (Color){ s, s, s, a };
        }
    }

    Image img = { 0 };
    img.data = pixels;
    img.width = size;
    img.height = size;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;

    Texture2D tex = LoadTextureFromImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);
    UnloadImage(img);
    return tex;
}

static void ResetCloudCluster(CloudCluster *c, float z, int layer) {
    c->layer = layer;
    float x = CloudRand(-260.0f, 260.0f);
    float y = 26.0f;
    float baseRadius = 18.0f;

    if (layer == 0) {
        y = CloudRand(-10.0f, 12.0f);
        baseRadius = CloudRand(22.0f, 36.0f);
    } else if (layer == 1) {
        x = CloudRand(-155.0f, 155.0f);
        y = CloudRand(16.0f, 56.0f);
        baseRadius = CloudRand(15.0f, 28.0f);
    } else {
        y = CloudRand(68.0f, 118.0f);
        baseRadius = CloudRand(26.0f, 44.0f);
    }

    c->pos = (Vector3){ x, y, z };
    c->drift = (Vector3){ CloudRand(-3.2f, 3.2f), CloudRand(-0.25f, 0.25f), CloudRand(-1.5f, 1.5f) };
    c->radius = baseRadius * 1.45f;

    for (int p = 0; p < CLOUD_PUFFS_PER_CLUSTER; p++) {
        float ang = ((float)p / (float)CLOUD_PUFFS_PER_CLUSTER) * 2.0f * PI + CloudRand(-0.35f, 0.35f);
        float spread = (p == 0) ? 0.0f : CloudRand(0.45f, 1.15f) * baseRadius;
        c->puffs[p].offset = (Vector3){
            cosf(ang) * spread * 1.35f,
            CloudRand(-0.25f, 0.42f) * baseRadius * 0.55f,
            sinf(ang) * spread * 0.85f
        };
        c->puffs[p].radius = baseRadius * CloudRand(0.75f, 1.32f);
        c->puffs[p].alpha = (layer == 2) ? CloudRand(0.32f, 0.52f) : CloudRand(0.46f, 0.72f);
        c->puffs[p].shadeBias = CloudRand(-0.08f, 0.10f);
    }
}

void CloudsInitWorld(GameWorld *w) {
    for (int i = 0; i < MAX_CLOUD_CLUSTERS; i++) {
        int layer = (i % 3);
        ResetCloudCluster(&w->clouds[i], -CloudRand(20.0f, 680.0f), layer);
    }
    w->cloudImmersion = 0.0f;
}

void CloudsUpdateWorld(GameWorld *w, float moveZ, float dt) {
    float maxImmersion = 0.0f;

    for (int i = 0; i < MAX_CLOUD_CLUSTERS; i++) {
        CloudCluster *c = &w->clouds[i];
        float speedScale = (c->layer == 0) ? 0.96f : ((c->layer == 1) ? 0.90f : 0.72f);
        c->pos.z += moveZ * speedScale + c->drift.z * dt;
        c->pos.x += c->drift.x * dt;
        c->pos.y += c->drift.y * dt;

        if (c->pos.z > 85.0f) {
            ResetCloudCluster(c, -CloudRand(580.0f, 700.0f), c->layer);
        }

        float distPlayer = Vector3Distance(w->playerPos, c->pos);
        if (distPlayer < c->radius * 1.15f) {
            float imm = Clamp(1.0f - distPlayer / (c->radius * 1.15f), 0.0f, 1.0f);
            if (imm > maxImmersion) maxImmersion = imm;
        }
    }

    w->cloudImmersion = Lerp(w->cloudImmersion, maxImmersion, Clamp(dt * 4.5f, 0.0f, 1.0f));
}

CloudRenderer CloudRendererInit(void) {
    CloudRenderer cr = { 0 };
    cr.puffTex = GenerateCloudPuffTexture();
    cr.cloudShader = LoadShader("assets/shaders/cloud.vs", "assets/shaders/cloud.fs");
    cr.useCloudShader = (cr.cloudShader.id > 0);

    if (cr.useCloudShader) {
        cr.locCamPos = GetShaderLocation(cr.cloudShader, "uCameraPos");
        cr.locSunDir = GetShaderLocation(cr.cloudShader, "uSunDir");
        cr.locCloudLit = GetShaderLocation(cr.cloudShader, "uCloudLit");
        cr.locCloudShadow = GetShaderLocation(cr.cloudShader, "uCloudShadow");
        cr.locSunGlow = GetShaderLocation(cr.cloudShader, "uSunGlow");
        cr.locFogColor = GetShaderLocation(cr.cloudShader, "uFogColor");
        cr.locFogStart = GetShaderLocation(cr.cloudShader, "uFogStart");
        cr.locFogEnd = GetShaderLocation(cr.cloudShader, "uFogEnd");
    }
    return cr;
}

static int ComparePuffsBackToFront(const void *a, const void *b) {
    const RenderPuff *pa = (const RenderPuff *)a;
    const RenderPuff *pb = (const RenderPuff *)b;
    if (pa->distSq < pb->distSq) return 1;
    if (pa->distSq > pb->distSq) return -1;
    return 0;
}

void CloudRendererDraw(const CloudRenderer *cr, const GameWorld *w, Camera3D cam) {
    RenderPuff list[MAX_CLOUD_CLUSTERS * CLOUD_PUFFS_PER_CLUSTER];
    int count = 0;

    for (int i = 0; i < MAX_CLOUD_CLUSTERS; i++) {
        const CloudCluster *c = &w->clouds[i];
        for (int p = 0; p < CLOUD_PUFFS_PER_CLUSTER; p++) {
            Vector3 wp = Vector3Add(c->pos, c->puffs[p].offset);
            if (wp.z > cam.position.z + 18.0f) continue;
            RenderPuff *rp = &list[count++];
            rp->pos = wp;
            rp->radius = c->puffs[p].radius;
            rp->alpha = c->puffs[p].alpha;
            rp->distSq = Vector3DistanceSqr(cam.position, wp);
        }
    }

    qsort(list, (size_t)count, sizeof(RenderPuff), ComparePuffsBackToFront);

    if (cr->useCloudShader) {
        SetShaderValue(cr->cloudShader, cr->locCamPos, &cam.position, SHADER_UNIFORM_VEC3);
        SetShaderValue(cr->cloudShader, cr->locSunDir, &w->tod.sunDir, SHADER_UNIFORM_VEC3);
        SetShaderValue(cr->cloudShader, cr->locCloudLit, &w->tod.cloudLitColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(cr->cloudShader, cr->locCloudShadow, &w->tod.cloudShadowColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(cr->cloudShader, cr->locSunGlow, &w->tod.sunGlowColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(cr->cloudShader, cr->locFogColor, &w->tod.fogColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(cr->cloudShader, cr->locFogStart, &w->tod.fogStart, SHADER_UNIFORM_FLOAT);
        SetShaderValue(cr->cloudShader, cr->locFogEnd, &w->tod.fogEnd, SHADER_UNIFORM_FLOAT);
        BeginShaderMode(cr->cloudShader);
    }

    rlDisableDepthMask();
    for (int i = 0; i < count; i++) {
        Color tint = { 255, 255, 255, (unsigned char)(Clamp(list[i].alpha, 0.0f, 1.0f) * 255.0f) };
        DrawBillboard(cam, cr->puffTex, list[i].pos, list[i].radius * 1.95f, tint);
    }
    rlEnableDepthMask();

    if (cr->useCloudShader) {
        EndShaderMode();
    }
}

void CloudRendererUnload(CloudRenderer *cr) {
    if (cr->puffTex.id > 0) UnloadTexture(cr->puffTex);
    if (cr->useCloudShader) UnloadShader(cr->cloudShader);
}
