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

