#include "game.h"
#include "storage.h"
#include "time_of_day.h"
#include "clouds.h"
#include "terrain.h"
#include "raymath.h"
#include <math.h>

static float RandRange(float minV, float maxV) {
    return minV + ((float)GetRandomValue(0, 10000) / 10000.0f) * (maxV - minV);
}

static void SpawnObstacle(Obstacle *o, float z, float difficulty) {
    o->active = true;
    if (GetRandomValue(0, 100) < 62) {
        o->type = OBS_SPIRE;
        float h = RandRange(24.0f, 48.0f + difficulty * 6.0f);
