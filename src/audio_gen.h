#ifndef AUDIO_GEN_H
#define AUDIO_GEN_H

#include "types.h"

typedef struct {
    bool initialized;
    bool usingExternalEngine;
    Sound engineLoop;
    Sound afterburnerLoop;
    Sound windLoop;
    Sound accelSfx;
    Sound decelSfx;
    Sound startupSfx;
