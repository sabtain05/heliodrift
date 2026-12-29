#ifndef CLOUDS_H
#define CLOUDS_H

#include "types.h"

typedef struct {
    Texture2D puffTex;
    Shader cloudShader;
    bool useCloudShader;
    int locCamPos;
