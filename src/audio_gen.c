#include "audio_gen.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

// Synthesized generic fighter jet turbofan audio (used when external audio files are absent).
static Sound CreateSynthesizedJetLoop(int mode) {
    const int sampleRate = 22050;
    const int frames = sampleRate * 2;
    short *data = (short *)RL_CALLOC((size_t)frames, sizeof(short));
