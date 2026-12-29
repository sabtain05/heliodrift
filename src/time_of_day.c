#include "time_of_day.h"
#include "storage.h"
#include "raymath.h"
#include <math.h>

typedef struct {
    float hour;
    Vector3 skyZenith;
    Vector3 skyMid;
    Vector3 skyHorizon;
    Vector3 sunColor;
    Vector3 sunGlow;
    Vector3 ambient;
    Vector3 fog;
    Vector3 cloudLit;
    Vector3 cloudShadow;
    float fogStart;
    float fogEnd;
    float sunIntensity;
    float moonIntensity;
    float starAlpha;
    float navLight;
} SkyKeyframe;

static const SkyKeyframe SKY_KEYS[] = {
