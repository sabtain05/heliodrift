#ifndef RENDERER_H
#define RENDERER_H

#include "types.h"
#include "terrain.h"
#include "clouds.h"

typedef struct {
    Shader solarShader;
    bool useSolarShader;
    Shader skyShader;
    bool useSkyShader;

    bool hasExternalJet;
    Model jetModel;
    Model skyDomeModel;
    Model coneModel;
    Model cubeModel;
    Model sphereModel;

    HimalayanTerrain terrain;
    CloudRenderer clouds;
    SkyStar stars[MAX_STARS];

    int locSunDir;
    int locSunColor;
    int locAmbientColor;
    int locCamPos;
    int locFogColor;
    int locFogStart;
    int locFogEnd;
    int locSunIntensity;
    int locTime;

    int locSkyZenith;
    int locSkyMid;
    int locSkyHorizon;
    int locSkySunDir;
    int locSkySunColor;
    int locSkySunGlow;
    int locSkySunIntensity;
    int locSkyMoonIntensity;
} GameRenderer;

GameRenderer RendererInit(void);
void RendererDraw(GameRenderer *r, const GameWorld *world);
void RendererUnload(GameRenderer *r);

#endif
