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
