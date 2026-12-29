#ifndef CLOUDS_H
#define CLOUDS_H

#include "types.h"

typedef struct {
    Texture2D puffTex;
    Shader cloudShader;
    bool useCloudShader;
    int locCamPos;
    int locSunDir;
    int locCloudLit;
    int locCloudShadow;
    int locSunGlow;
    int locFogColor;
    int locFogStart;
    int locFogEnd;
} CloudRenderer;

void CloudsInitWorld(GameWorld *w);
