#include "time_of_day.h"
#include "storage.h"
#include "raymath.h"
#include <math.h>

typedef struct {
    float hour;
    Vector3 skyZenith;
    Vector3 skyMid;
    Vector3 skyHorizon;
