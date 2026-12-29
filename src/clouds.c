#include "clouds.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    Vector3 pos;
    float radius;
    float alpha;
