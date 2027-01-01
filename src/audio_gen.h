#ifndef AUDIO_GEN_H
#define AUDIO_GEN_H

#include "types.h"

typedef struct {
    bool initialized;
    bool usingExternalEngine;
    Sound engineLoop;
    Sound turbineWhineLoop;
    Sound afterburnerLoop;
    Sound windLoop;
    Sound accelSfx;
    Sound decelSfx;
    Sound rwrBeepSfx;
    Sound gpwsBeepSfx;
    Sound flareSfx;
    Sound interceptorLaunchSfx;
    Sound interceptBoomSfx;
    Sound crashSfx;
    Sound startupSfx;
    bool hasAccel;
    bool hasDecel;
    bool hasStartup;
    float masterFade;
    float abFade;
    float rwrTimer;
    float gpwsTimer;
    float prevSpeedKmh;
    bool prevAfterburner;
} GameAudio;

GameAudio AudioSystemInit(void);
void AudioSystemUnlockAndStart(GameAudio *a);
void AudioSystemUpdate(GameAudio *a, const GameWorld *world, float dt);
void AudioSystemUnload(GameAudio *a);

#endif
