#ifndef TERRAIN_H
#define TERRAIN_H

#include "types.h"

typedef struct {
    Mesh mesh;
    Model model;
    float baseWorldZ;
    float renderZ;
