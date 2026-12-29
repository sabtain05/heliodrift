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
    { 0.0f,
      { 0.015f, 0.030f, 0.078f }, { 0.035f, 0.065f, 0.145f }, { 0.065f, 0.105f, 0.205f },
      { 0.56f, 0.68f, 0.92f }, { 0.32f, 0.45f, 0.72f }, { 0.11f, 0.15f, 0.24f },
      { 0.055f, 0.088f, 0.165f }, { 0.26f, 0.33f, 0.48f }, { 0.07f, 0.10f, 0.18f },
      90.0f, 520.0f, 0.18f, 0.85f, 1.00f, 1.00f },
    { 4.5f,
      { 0.025f, 0.045f, 0.105f }, { 0.065f, 0.095f, 0.185f }, { 0.165f, 0.155f, 0.245f },
      { 0.68f, 0.72f, 0.88f }, { 0.46f, 0.42f, 0.58f }, { 0.14f, 0.17f, 0.26f },
      { 0.110f, 0.135f, 0.220f }, { 0.34f, 0.38f, 0.50f }, { 0.09f, 0.12f, 0.20f },
      95.0f, 510.0f, 0.24f, 0.62f, 0.85f, 0.95f },
