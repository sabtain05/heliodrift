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
    { 6.0f,
      { 0.120f, 0.260f, 0.520f }, { 0.420f, 0.580f, 0.780f }, { 0.980f, 0.760f, 0.520f },
      { 1.00f, 0.84f, 0.58f }, { 1.00f, 0.78f, 0.48f }, { 0.46f, 0.44f, 0.46f },
      { 0.820f, 0.740f, 0.660f }, { 1.00f, 0.91f, 0.78f }, { 0.50f, 0.52f, 0.62f },
      85.0f, 540.0f, 0.86f, 0.00f, 0.12f, 0.38f },
    { 8.5f,
      { 0.130f, 0.380f, 0.740f }, { 0.420f, 0.680f, 0.920f }, { 0.880f, 0.880f, 0.840f },
      { 1.00f, 0.94f, 0.82f }, { 1.00f, 0.92f, 0.76f }, { 0.52f, 0.58f, 0.66f },
      { 0.760f, 0.830f, 0.900f }, { 0.99f, 0.98f, 0.95f }, { 0.62f, 0.69f, 0.79f },
      115.0f, 640.0f, 1.02f, 0.00f, 0.00f, 0.08f },
    { 12.5f,
      { 0.085f, 0.360f, 0.760f }, { 0.280f, 0.620f, 0.920f }, { 0.740f, 0.870f, 0.970f },
      { 1.00f, 0.98f, 0.93f }, { 0.96f, 0.96f, 0.92f }, { 0.56f, 0.64f, 0.74f },
      { 0.710f, 0.830f, 0.940f }, { 1.00f, 1.00f, 1.00f }, { 0.66f, 0.74f, 0.84f },
      155.0f, 760.0f, 1.15f, 0.00f, 0.00f, 0.00f },
    { 15.5f,
      { 0.110f, 0.370f, 0.720f }, { 0.360f, 0.620f, 0.860f }, { 0.860f, 0.840f, 0.780f },
      { 1.00f, 0.92f, 0.76f }, { 1.00f, 0.86f, 0.64f }, { 0.52f, 0.56f, 0.62f },
      { 0.780f, 0.810f, 0.820f }, { 1.00f, 0.95f, 0.86f }, { 0.58f, 0.62f, 0.70f },
      130.0f, 680.0f, 1.05f, 0.00f, 0.00f, 0.05f },
    { 17.4f,
      { 0.120f, 0.210f, 0.420f }, { 0.480f, 0.340f, 0.320f }, { 0.990f, 0.540f, 0.200f },
      { 1.00f, 0.62f, 0.26f }, { 1.00f, 0.54f, 0.18f }, { 0.42f, 0.30f, 0.26f },
      { 0.840f, 0.520f, 0.320f }, { 1.00f, 0.74f, 0.42f }, { 0.34f, 0.22f, 0.24f },
      95.0f, 560.0f, 0.95f, 0.00f, 0.08f, 0.55f },
    { 19.0f,
      { 0.032f, 0.055f, 0.135f }, { 0.095f, 0.110f, 0.215f }, { 0.290f, 0.175f, 0.190f },
      { 0.66f, 0.66f, 0.84f }, { 0.54f, 0.38f, 0.44f }, { 0.16f, 0.17f, 0.25f },
      { 0.130f, 0.135f, 0.215f }, { 0.36f, 0.36f, 0.46f }, { 0.10f, 0.11f, 0.19f },
      90.0f, 520.0f, 0.28f, 0.60f, 0.72f, 0.92f },
    { 24.0f,
      { 0.015f, 0.030f, 0.078f }, { 0.035f, 0.065f, 0.145f }, { 0.065f, 0.105f, 0.205f },
      { 0.56f, 0.68f, 0.92f }, { 0.32f, 0.45f, 0.72f }, { 0.11f, 0.15f, 0.24f },
      { 0.055f, 0.088f, 0.165f }, { 0.26f, 0.33f, 0.48f }, { 0.07f, 0.10f, 0.18f },
      90.0f, 520.0f, 0.18f, 0.85f, 1.00f, 1.00f }
};

static const int SKY_KEY_COUNT = (int)(sizeof(SKY_KEYS) / sizeof(SKY_KEYS[0]));

static TimePhase ClassifyPhase(float h) {
    if (h >= 5.0f && h < 11.0f) return PHASE_MORNING;
    if (h >= 11.0f && h < 16.0f) return PHASE_NOON;
    if (h >= 16.0f && h < 19.0f) return PHASE_EVENING;
    return PHASE_NIGHT;
}

static Vector3 ComputeCelestialDir(float h) {
    if (h >= 5.0f && h <= 19.0f) {
        float dayT = (h - 5.0f) / 14.0f;
        float elev = sinf(dayT * PI) * 0.82f + 0.08f;
        float azim = Lerp(-0.85f, 0.85f, dayT);
        return Vector3Normalize((Vector3){ azim, elev, -0.82f });
    }
    float nightH = (h >= 19.0f) ? (h - 19.0f) : (h + 5.0f);
    float nightT = nightH / 10.0f;
    float elev = sinf(nightT * PI) * 0.62f + 0.16f;
    float azim = Lerp(0.65f, -0.65f, nightT);
    return Vector3Normalize((Vector3){ azim, elev, -0.88f });
}

static void SampleSkyAtHour(TimeOfDayState *tod, float h, float blend) {
    while (h < 0.0f) h += 24.0f;
    while (h >= 24.0f) h -= 24.0f;

    int idx = 0;
    for (int i = 0; i < SKY_KEY_COUNT - 1; i++) {
        if (h >= SKY_KEYS[i].hour && h <= SKY_KEYS[i + 1].hour) {
            idx = i;
            break;
        }
    }

    const SkyKeyframe *a = &SKY_KEYS[idx];
    const SkyKeyframe *b = &SKY_KEYS[idx + 1];
    float span = b->hour - a->hour;
    float t = (span > 0.0001f) ? Clamp((h - a->hour) / span, 0.0f, 1.0f) : 0.0f;
    t = t * t * (3.0f - 2.0f * t);

    Vector3 zCol = Vector3Lerp(a->skyZenith, b->skyZenith, t);
    Vector3 mCol = Vector3Lerp(a->skyMid, b->skyMid, t);
    Vector3 hCol = Vector3Lerp(a->skyHorizon, b->skyHorizon, t);
    Vector3 sCol = Vector3Lerp(a->sunColor, b->sunColor, t);
    Vector3 gCol = Vector3Lerp(a->sunGlow, b->sunGlow, t);
    Vector3 aCol = Vector3Lerp(a->ambient, b->ambient, t);
    Vector3 fCol = Vector3Lerp(a->fog, b->fog, t);
    Vector3 cLit = Vector3Lerp(a->cloudLit, b->cloudLit, t);
    Vector3 cShd = Vector3Lerp(a->cloudShadow, b->cloudShadow, t);
    Vector3 sDir = ComputeCelestialDir(h);

    tod->localHours = h;
    tod->hour = (int)floorf(h) % 24;
    tod->minute = (int)floorf((h - floorf(h)) * 60.0f) % 60;
    tod->phase = ClassifyPhase(h);

    tod->skyZenith = Vector3Lerp(tod->skyZenith, zCol, blend);
    tod->skyMid = Vector3Lerp(tod->skyMid, mCol, blend);
    tod->skyHorizon = Vector3Lerp(tod->skyHorizon, hCol, blend);
    tod->sunDir = Vector3Normalize(Vector3Lerp(tod->sunDir, sDir, blend));
    tod->sunColor = Vector3Lerp(tod->sunColor, sCol, blend);
    tod->sunGlowColor = Vector3Lerp(tod->sunGlowColor, gCol, blend);
    tod->ambientColor = Vector3Lerp(tod->ambientColor, aCol, blend);
    tod->fogColor = Vector3Lerp(tod->fogColor, fCol, blend);
    tod->cloudLitColor = Vector3Lerp(tod->cloudLitColor, cLit, blend);
    tod->cloudShadowColor = Vector3Lerp(tod->cloudShadowColor, cShd, blend);

    tod->fogStart = Lerp(tod->fogStart, Lerp(a->fogStart, b->fogStart, t), blend);
    tod->fogEnd = Lerp(tod->fogEnd, Lerp(a->fogEnd, b->fogEnd, t), blend);
    tod->sunIntensity = Lerp(tod->sunIntensity, Lerp(a->sunIntensity, b->sunIntensity, t), blend);
    tod->moonIntensity = Lerp(tod->moonIntensity, Lerp(a->moonIntensity, b->moonIntensity, t), blend);
    tod->starAlpha = Lerp(tod->starAlpha, Lerp(a->starAlpha, b->starAlpha, t), blend);
    tod->navLightIntensity = Lerp(tod->navLightIntensity, Lerp(a->navLight, b->navLight, t), blend);
}

void TimeOfDayInit(TimeOfDayState *tod) {
    *tod = (TimeOfDayState){ 0 };
    tod->sunDir = (Vector3){ 0.2f, 0.5f, -0.8f };
    float h = BridgeGetLocalHours();
    SampleSkyAtHour(tod, h, 1.0f);
}

void TimeOfDayUpdate(TimeOfDayState *tod, float dt) {
    float targetHour = BridgeGetLocalHours();
    float blend = Clamp(dt * 1.8f, 0.02f, 1.0f);
    SampleSkyAtHour(tod, targetHour, blend);
}

const char *TimeOfDayPhaseName(TimePhase phase) {
    switch (phase) {
        case PHASE_MORNING: return "MORNING";
        case PHASE_NOON:    return "NOON";
        case PHASE_EVENING: return "EVENING";
        default:            return "NIGHT";
    }
}
