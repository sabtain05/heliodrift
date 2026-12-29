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
