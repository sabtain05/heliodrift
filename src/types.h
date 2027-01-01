#ifndef TYPES_H
#define TYPES_H

#include "config.h"
#include <stdbool.h>

typedef enum {
    STATE_TITLE = 0,
    STATE_PLAYING = 1,
    STATE_PAUSED = 2,
    STATE_CRASHED = 3
} GameState;

typedef enum {
    CRASH_NONE = 0,
    CRASH_TERRAIN = 1,
    CRASH_MISSILE = 2
} CrashReason;

typedef enum {
    PHASE_MORNING = 0,
    PHASE_NOON = 1,
    PHASE_EVENING = 2,
    PHASE_NIGHT = 3
} TimePhase;

typedef struct {
    float localHours;
    int hour;
    int minute;
    TimePhase phase;
    Vector3 skyZenith;
    Vector3 skyMid;
    Vector3 skyHorizon;
    Vector3 sunDir;
    Vector3 sunColor;
    Vector3 sunGlowColor;
    Vector3 ambientColor;
    Vector3 fogColor;
    Vector3 cloudLitColor;
    Vector3 cloudShadowColor;
    float fogStart;
    float fogEnd;
    float sunIntensity;
    float moonIntensity;
    float starAlpha;
    float navLightIntensity;
} TimeOfDayState;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    float age;
    float turnRate;
    int decoyFlareIdx;
    bool tracking;
    bool decoyed;
    bool active;
} SamMissile;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    float life;
    float maxLife;
    bool active;
} CounterFlare;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    float age;
    int targetMissileIdx;
    bool active;
} CounterMissile;

typedef struct {
    Vector3 offset;
    float radius;
    float alpha;
    float shadeBias;
} CloudPuff;

typedef struct {
    Vector3 pos;
    Vector3 drift;
    float radius;
    int layer;
    CloudPuff puffs[CLOUD_PUFFS_PER_CLUSTER];
} CloudCluster;

typedef struct {
    Vector3 dir;
    float size;
    float phase;
    float brightness;
} SkyStar;

typedef struct {
    Vector3 pos;
    Vector3 vel;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
} Particle;

typedef struct {
    GameState state;
    CrashReason crashReason;
    Vector3 playerPos;
    Vector3 playerVel;
    float speedKmh;
    float targetSpeedKmh;
    float displaySpeedKmh;
    float bankAngle;
    float pitchAngle;
    float yawAngle;
    float distance;
    float worldOffsetZ;
    float elapsed;
    float shakeTimer;
    float difficulty;
    float cloudImmersion;
    float terrainWarning;
    float missileAlert;
    float flareCooldown;
    float interceptorCooldown;
    float missileSpawnTimer;
    float trailTimer;
    int interceptorWingSide;
    bool afterburnerActive;
    bool flareJustFired;
    bool interceptorJustFired;
    bool interceptJustHappened;
    bool crashJustHappened;

    Vector3 camPos;
    Vector3 camTarget;
    float camRoll;

    TimeOfDayState tod;
    SamMissile missiles[MAX_MISSILES];
    CounterFlare flares[MAX_FLARES];
    CounterMissile interceptors[MAX_INTERCEPTORS];
    CloudCluster clouds[MAX_CLOUD_CLUSTERS];
    Particle particles[MAX_PARTICLES];
} GameWorld;

#endif
