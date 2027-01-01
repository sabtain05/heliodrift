#include "audio_gen.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

static Sound BuildSoundFromSamples(short *data, int frames, int sampleRate) {
    Wave w = { 0 };
    w.frameCount = (unsigned int)frames;
    w.sampleRate = (unsigned int)sampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = data;
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

// Synthesized 44.1kHz generic fighter jet turbofan, compressor whine, afterburner, and canopy wind
static Sound CreateSynthesizedJetLoop(int mode) {
    const int sampleRate = 44100;
    const int frames = sampleRate * 2;
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
    float lp1 = 0.0f;
    float lp2 = 0.0f;
    float lp3 = 0.0f;
    float hp = 0.0f;
    unsigned int seed = (mode == 0) ? 135791u : ((mode == 1) ? 442917u : ((mode == 2) ? 918273u : 619283u));

    for (int i = 0; i < frames; i++) {
        seed = seed * 1664525u + 1013904223u;
        float noise = ((float)(seed & 0xFFFF) / 32768.0f) - 1.0f;
        float t = (float)i / (float)sampleRate;
        float val = 0.0f;

        if (mode == 2) {
            // High-altitude canopy airflow & slipstream rush
            lp1 += (noise - lp1) * 0.075f;
            hp = noise - lp1;
            lp2 += (hp - lp2) * 0.14f;
            float gust = 0.88f + 0.12f * sinf(2.0f * PI * 1.5f * t);
            val = (lp1 * 0.34f + lp2 * 0.28f) * gust;
        } else if (mode == 1) {
            // Afterburner reheat roar: deep sub-bass rumble + crackling supersonic exhaust
            lp1 += (noise - lp1) * 0.28f;
            lp2 += (lp1 - lp2) * 0.045f;
            lp3 += (noise - lp3) * 0.018f;
            float flutter = 0.85f + 0.15f * sinf(2.0f * PI * 24.0f * t);
            float sub = sinf(2.0f * PI * 58.0f * t) * 0.22f + sinf(2.0f * PI * 92.0f * t) * 0.12f;
            val = (lp3 * 1.35f + lp2 * 0.65f + lp1 * 0.22f + sub) * flutter;
        } else if (mode == 3) {
            // High-pressure N2 compressor turbine whine (subtle realistic jet spool)
            lp1 += (noise - lp1) * 0.12f;
            float whine = sinf(2.0f * PI * 1240.0f * t) * 0.14f
                        + sinf(2.0f * PI * 1860.0f * t) * 0.08f
                        + sinf(2.0f * PI * 2480.0f * t) * 0.04f;
            val = whine + (noise - lp1) * 0.04f;
        } else {
            // Core RD-93 style turbofan jet exhaust + N1 fan blade harmonics
            lp1 += (noise - lp1) * 0.16f;
            lp2 += (lp1 - lp2) * 0.055f;
            lp3 += (lp2 - lp3) * 0.025f;
            float fan = sinf(2.0f * PI * 140.0f * t) * 0.10f
                      + sinf(2.0f * PI * 280.0f * t) * 0.06f
                      + sinf(2.0f * PI * 420.0f * t) * 0.03f;
            float mod = 0.92f + 0.08f * sinf(2.0f * PI * 6.5f * t);
            val = (lp3 * 0.95f + lp2 * 0.48f + fan) * mod;
        }

        float env = 1.0f;
        if (i < 1024) env = (float)i / 1024.0f;
        else if (i > frames - 1024) env = (float)(frames - i) / 1024.0f;
        data[i] = (short)(Clamp(val * (0.86f + 0.14f * env), -1.0f, 1.0f) * 29500.0f);
    }

    return BuildSoundFromSamples(data, frames, sampleRate);
}

static Sound CreateTransitionSfx(bool isAccel) {
    const int sampleRate = 44100;
    const int frames = (int)(sampleRate * 0.85f);
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
    float lp = 0.0f;
    float phase = 0.0f;
    unsigned int seed = isAccel ? 771231u : 552197u;

    for (int i = 0; i < frames; i++) {
        float u = (float)i / (float)frames;
        seed = seed * 1664525u + 1013904223u;
        float noise = ((float)(seed & 0xFFFF) / 32768.0f) - 1.0f;
        lp += (noise - lp) * (isAccel ? 0.16f : 0.09f);

        float freq = isAccel ? Lerp(420.0f, 1450.0f, u) : Lerp(1280.0f, 340.0f, u);
        phase += 2.0f * PI * freq / (float)sampleRate;
        float env = sinf(u * PI);
        float val = (lp * 0.52f + sinf(phase) * 0.14f) * env;
        data[i] = (short)(Clamp(val, -1.0f, 1.0f) * 26000.0f);
    }

    return BuildSoundFromSamples(data, frames, sampleRate);
}

static Sound CreateCockpitTone(float freqA, float freqB, float durationSec) {
    const int sampleRate = 44100;
    const int frames = (int)(sampleRate * durationSec);
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));

    for (int i = 0; i < frames; i++) {
        float u = (float)i / (float)frames;
        float t = (float)i / (float)sampleRate;
        float f = (u < 0.5f) ? freqA : freqB;
        float env = (u < 0.08f) ? (u / 0.08f) : ((u > 0.85f) ? ((1.0f - u) / 0.15f) : 1.0f);
        float tone = sinf(2.0f * PI * f * t) * 0.65f + sinf(2.0f * PI * f * 2.0f * t) * 0.18f;
        data[i] = (short)(Clamp(tone * env * 0.55f, -1.0f, 1.0f) * 28000.0f);
    }

    return BuildSoundFromSamples(data, frames, sampleRate);
}

static Sound CreateFlarePopSfx(void) {
    const int sampleRate = 44100;
    const int frames = (int)(sampleRate * 0.36f);
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
    float lp = 0.0f;
    unsigned int seed = 314159u;

    for (int i = 0; i < frames; i++) {
        float u = (float)i / (float)frames;
        seed = seed * 1664525u + 1013904223u;
        float noise = ((float)(seed & 0xFFFF) / 32768.0f) - 1.0f;
        lp += (noise - lp) * 0.22f;
        float pop = expf(-u * 14.0f) * sinf(2.0f * PI * 190.0f * ((float)i / (float)sampleRate));
        float hiss = (noise - lp) * expf(-u * 4.5f) * 0.55f;
        data[i] = (short)(Clamp(pop * 0.75f + hiss, -1.0f, 1.0f) * 29000.0f);
    }

    return BuildSoundFromSamples(data, frames, sampleRate);
}

static Sound CreateCrashBoomSfx(void) {
    const int sampleRate = 44100;
    const int frames = (int)(sampleRate * 1.15f);
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
    float lp = 0.0f;
    float lp2 = 0.0f;
    unsigned int seed = 882143u;

    for (int i = 0; i < frames; i++) {
        float u = (float)i / (float)frames;
        float t = (float)i / (float)sampleRate;
        seed = seed * 1664525u + 1013904223u;
        float noise = ((float)(seed & 0xFFFF) / 32768.0f) - 1.0f;
        lp += (noise - lp) * 0.09f;
        lp2 += (lp - lp2) * 0.03f;
        float boom = sinf(2.0f * PI * Lerp(95.0f, 28.0f, u) * t) * expf(-u * 4.2f);
        float debris = (lp2 * 1.4f + lp * 0.4f) * expf(-u * 2.6f);
        data[i] = (short)(Clamp(boom * 0.75f + debris * 0.70f, -1.0f, 1.0f) * 31000.0f);
    }

    return BuildSoundFromSamples(data, frames, sampleRate);
}

static Sound CreateInterceptorLaunchSfx(void) {
    const int sampleRate = 44100;
    const int frames = (int)(sampleRate * 0.52f);
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
    float lp = 0.0f;
    float phase = 0.0f;
    unsigned int seed = 994123u;

    for (int i = 0; i < frames; i++) {
        float u = (float)i / (float)frames;
        seed = seed * 1664525u + 1013904223u;
        float noise = ((float)(seed & 0xFFFF) / 32768.0f) - 1.0f;
        lp += (noise - lp) * 0.25f;
        float freq = Lerp(280.0f, 1680.0f, u);
        phase += 2.0f * PI * freq / (float)sampleRate;
        float env = (u < 0.08f) ? (u / 0.08f) : expf(-(u - 0.08f) * 3.8f);
        float val = (lp * 0.68f + sinf(phase) * 0.16f) * env;
        data[i] = (short)(Clamp(val, -1.0f, 1.0f) * 29500.0f);
    }

    return BuildSoundFromSamples(data, frames, sampleRate);
}

GameAudio AudioSystemInit(void) {
    GameAudio a = { 0 };
    InitAudioDevice();
    a.initialized = IsAudioDeviceReady();
    a.masterFade = 0.0f;
    a.abFade = 0.0f;
    a.prevSpeedKmh = SPEED_CRUISE_KMH;
    if (!a.initialized) return a;

    if (FileExists("assets/audio/engine.ogg")) {
        a.engineLoop = LoadSound("assets/audio/engine.ogg");
        a.usingExternalEngine = true;
    } else {
        a.engineLoop = CreateSynthesizedJetLoop(0);
    }

    a.afterburnerLoop = CreateSynthesizedJetLoop(1);
    a.turbineWhineLoop = CreateSynthesizedJetLoop(3);

    if (FileExists("assets/audio/wind.ogg")) {
        a.windLoop = LoadSound("assets/audio/wind.ogg");
    } else {
        a.windLoop = CreateSynthesizedJetLoop(2);
    }

    if (FileExists("assets/audio/acceleration.ogg")) {
        a.accelSfx = LoadSound("assets/audio/acceleration.ogg");
    } else {
        a.accelSfx = CreateTransitionSfx(true);
    }
    a.hasAccel = true;

    a.decelSfx = CreateTransitionSfx(false);
    a.hasDecel = true;

    a.rwrBeepSfx = CreateCockpitTone(1180.0f, 1520.0f, 0.11f);
    a.gpwsBeepSfx = CreateCockpitTone(780.0f, 520.0f, 0.16f);
    a.flareSfx = CreateFlarePopSfx();
    a.interceptorLaunchSfx = CreateInterceptorLaunchSfx();
    a.interceptBoomSfx = CreateCrashBoomSfx();
    a.crashSfx = CreateCrashBoomSfx();

    if (FileExists("assets/audio/startup.ogg")) {
        a.startupSfx = LoadSound("assets/audio/startup.ogg");
        a.hasStartup = true;
    }

    return a;
}

void AudioSystemUnlockAndStart(GameAudio *a) {
    if (!a->initialized) return;
    if (a->hasStartup && !IsSoundPlaying(a->startupSfx)) {
        SetSoundVolume(a->startupSfx, 0.55f);
        PlaySound(a->startupSfx);
    }
    if (!IsSoundPlaying(a->engineLoop)) PlaySound(a->engineLoop);
    if (!IsSoundPlaying(a->turbineWhineLoop)) PlaySound(a->turbineWhineLoop);
    if (!IsSoundPlaying(a->afterburnerLoop)) PlaySound(a->afterburnerLoop);
    if (!IsSoundPlaying(a->windLoop)) PlaySound(a->windLoop);
}

void AudioSystemUpdate(GameAudio *a, const GameWorld *world, float dt) {
    if (!a->initialized) return;

    if (world->crashJustHappened) {
        SetSoundVolume(a->crashSfx, 0.78f);
        PlaySound(a->crashSfx);
    }

    float targetFade = (world->state == STATE_PLAYING) ? 1.0f : (world->state == STATE_PAUSED ? 0.14f : 0.0f);
    a->masterFade = Lerp(a->masterFade, targetFade, Clamp(dt * 3.2f, 0.0f, 1.0f));
    a->abFade = Lerp(a->abFade, world->afterburnerActive ? 1.0f : 0.0f, Clamp(dt * 4.5f, 0.0f, 1.0f));

    if (world->state == STATE_PLAYING) {
        if (!IsSoundPlaying(a->engineLoop)) PlaySound(a->engineLoop);
        if (!IsSoundPlaying(a->turbineWhineLoop)) PlaySound(a->turbineWhineLoop);
        if (!IsSoundPlaying(a->afterburnerLoop)) PlaySound(a->afterburnerLoop);
        if (!IsSoundPlaying(a->windLoop)) PlaySound(a->windLoop);
    } else if (a->masterFade < 0.01f) {
        if (IsSoundPlaying(a->engineLoop)) StopSound(a->engineLoop);
        if (IsSoundPlaying(a->turbineWhineLoop)) StopSound(a->turbineWhineLoop);
        if (IsSoundPlaying(a->afterburnerLoop)) StopSound(a->afterburnerLoop);
        if (IsSoundPlaying(a->windLoop)) StopSound(a->windLoop);
        return;
    }

    float speedNorm = Clamp((world->speedKmh - SPEED_MIN_KMH) / (SPEED_MAX_KMH - SPEED_MIN_KMH), 0.0f, 1.0f);
    float bankLoad = Clamp(fabsf(world->bankAngle) / 0.68f, 0.0f, 1.0f);

    SetSoundPitch(a->engineLoop, 0.78f + speedNorm * 0.66f);
    SetSoundVolume(a->engineLoop, (0.34f + speedNorm * 0.34f) * a->masterFade);

    SetSoundPitch(a->turbineWhineLoop, 0.72f + speedNorm * 0.85f);
    SetSoundVolume(a->turbineWhineLoop, (0.09f + speedNorm * 0.14f) * a->masterFade);

    SetSoundPitch(a->afterburnerLoop, 0.86f + speedNorm * 0.36f);
    SetSoundVolume(a->afterburnerLoop, 0.44f * a->abFade * a->masterFade);

    SetSoundPitch(a->windLoop, 0.82f + speedNorm * 0.58f + bankLoad * 0.14f);
    SetSoundVolume(a->windLoop, (0.14f + speedNorm * 0.36f + bankLoad * 0.10f + world->cloudImmersion * 0.14f) * a->masterFade);

    if (world->afterburnerActive && !a->prevAfterburner && a->hasAccel) {
        SetSoundVolume(a->accelSfx, 0.45f * a->masterFade);
        PlaySound(a->accelSfx);
    } else if (!world->afterburnerActive && a->prevAfterburner && a->hasDecel) {
        SetSoundVolume(a->decelSfx, 0.35f * a->masterFade);
        PlaySound(a->decelSfx);
    }

    if (world->flareJustFired) {
        SetSoundVolume(a->flareSfx, 0.58f * a->masterFade);
        PlaySound(a->flareSfx);
    }

    if (world->interceptorJustFired) {
        SetSoundVolume(a->interceptorLaunchSfx, 0.62f * a->masterFade);
        PlaySound(a->interceptorLaunchSfx);
    }

    if (world->interceptJustHappened) {
        SetSoundPitch(a->interceptBoomSfx, 1.28f);
        SetSoundVolume(a->interceptBoomSfx, 0.66f * a->masterFade);
        PlaySound(a->interceptBoomSfx);
    }

    // Cockpit RWR missile lock warning pulses faster as SAM closes in
    if (world->state == STATE_PLAYING && world->missileAlert > 0.25f) {
        a->rwrTimer -= dt;
        if (a->rwrTimer <= 0.0f) {
            SetSoundVolume(a->rwrBeepSfx, (0.28f + world->missileAlert * 0.26f) * a->masterFade);
            PlaySound(a->rwrBeepSfx);
            a->rwrTimer = Lerp(0.46f, 0.15f, world->missileAlert);
        }
    } else {
        a->rwrTimer = 0.0f;
    }

    // Cockpit GPWS terrain proximity warning
    if (world->state == STATE_PLAYING && world->terrainWarning > 0.30f) {
        a->gpwsTimer -= dt;
        if (a->gpwsTimer <= 0.0f) {
            SetSoundVolume(a->gpwsBeepSfx, (0.30f + world->terrainWarning * 0.25f) * a->masterFade);
            PlaySound(a->gpwsBeepSfx);
            a->gpwsTimer = Lerp(0.55f, 0.22f, world->terrainWarning);
        }
    } else {
        a->gpwsTimer = 0.0f;
    }

    a->prevAfterburner = world->afterburnerActive;
    a->prevSpeedKmh = world->speedKmh;
}

void AudioSystemUnload(GameAudio *a) {
    if (!a->initialized) return;
    UnloadSound(a->engineLoop);
    UnloadSound(a->turbineWhineLoop);
    UnloadSound(a->afterburnerLoop);
    UnloadSound(a->windLoop);
    UnloadSound(a->rwrBeepSfx);
    UnloadSound(a->gpwsBeepSfx);
    UnloadSound(a->flareSfx);
    UnloadSound(a->interceptorLaunchSfx);
    UnloadSound(a->interceptBoomSfx);
    UnloadSound(a->crashSfx);
    if (a->hasAccel) UnloadSound(a->accelSfx);
    if (a->hasDecel) UnloadSound(a->decelSfx);
    if (a->hasStartup) UnloadSound(a->startupSfx);
    CloseAudioDevice();
}
