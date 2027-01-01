#ifndef CONFIG_H
#define CONFIG_H

#include "raylib.h"

#define WORLD_MAX_X 68.0f
#define WORLD_MIN_Y -18.0f
#define WORLD_MAX_Y 62.0f

#define SPEED_MIN_KMH 480.0f
#define SPEED_CRUISE_KMH 840.0f
#define SPEED_MAX_KMH 1480.0f
#define SPEED_TO_WORLD 0.088f

#define MAX_MISSILES 6
#define MAX_FLARES 18
#define MAX_INTERCEPTORS 8
#define MAX_CLOUD_CLUSTERS 36
#define CLOUD_PUFFS_PER_CLUSTER 6
#define MAX_PARTICLES 160
#define MAX_STARS 180

#define TERRAIN_CHUNKS 9
#define TERRAIN_GRID_X 52
#define TERRAIN_GRID_Z 16
#define TERRAIN_WIDTH 740.0f
#define TERRAIN_CHUNK_LEN 94.0f

#define FLARE_COOLDOWN_SEC 2.6f

#define COLOR_HAZARD_RED   (Color){ 239, 68, 68, 255 }
#define COLOR_HAZARD_AMBER (Color){ 245, 158, 11, 255 }

#endif
