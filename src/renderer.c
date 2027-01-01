#include "renderer.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>

static void InitStarfield(SkyStar *stars) {
    unsigned int seed = 420197u;
    for (int i = 0; i < MAX_STARS; i++) {
        seed = seed * 1664525u + 1013904223u;
        float u = (float)(seed & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float v = (float)(seed & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float w = (float)(seed & 0xFFFF) / 65535.0f;

        float azim = u * 2.0f * PI;
        float elev = 0.08f + v * 0.88f;
        float cosE = cosf(elev * PI * 0.5f);
        stars[i].dir = Vector3Normalize((Vector3){
            cosf(azim) * cosE,
            sinf(elev * PI * 0.5f),
            sinf(azim) * cosE
        });
        stars[i].size = 0.60f + w * 1.15f;
        stars[i].phase = u * 12.0f;
        stars[i].brightness = 0.55f + w * 0.45f;
    }
}

GameRenderer RendererInit(void) {
    GameRenderer r = { 0 };
    r.solarShader = LoadShader("assets/shaders/solar_aero.vs", "assets/shaders/solar_aero.fs");
    r.useSolarShader = (r.solarShader.id > 0);

    r.skyShader = LoadShader("assets/shaders/sky_dome.vs", "assets/shaders/sky_dome.fs");
    r.useSkyShader = (r.skyShader.id > 0);

    r.skyDomeModel = LoadModelFromMesh(GenMeshSphere(1.0f, 20, 14));
    r.coneModel = LoadModelFromMesh(GenMeshCone(1.0f, 1.0f, 10));
    r.cubeModel = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    r.sphereModel = LoadModelFromMesh(GenMeshSphere(1.0f, 12, 12));

    if (FileExists("assets/models/jf17.glb")) {
        r.jetModel = LoadModel("assets/models/jf17.glb");
        r.hasExternalJet = (r.jetModel.meshCount > 0);
    }

    if (r.useSolarShader) {
        r.locSunDir = GetShaderLocation(r.solarShader, "uSunDir");
        r.locSunColor = GetShaderLocation(r.solarShader, "uSunColor");
        r.locAmbientColor = GetShaderLocation(r.solarShader, "uAmbientColor");
        r.locCamPos = GetShaderLocation(r.solarShader, "uCameraPos");
        r.locFogColor = GetShaderLocation(r.solarShader, "uFogColor");
        r.locFogStart = GetShaderLocation(r.solarShader, "uFogStart");
        r.locFogEnd = GetShaderLocation(r.solarShader, "uFogEnd");
        r.locSunIntensity = GetShaderLocation(r.solarShader, "uSunIntensity");
        r.locTime = GetShaderLocation(r.solarShader, "uTime");

        r.coneModel.materials[0].shader = r.solarShader;
        r.cubeModel.materials[0].shader = r.solarShader;
        r.sphereModel.materials[0].shader = r.solarShader;
    }

    if (r.useSkyShader) {
        r.locSkyZenith = GetShaderLocation(r.skyShader, "uSkyZenith");
        r.locSkyMid = GetShaderLocation(r.skyShader, "uSkyMid");
        r.locSkyHorizon = GetShaderLocation(r.skyShader, "uSkyHorizon");
        r.locSkySunDir = GetShaderLocation(r.skyShader, "uSunDir");
        r.locSkySunColor = GetShaderLocation(r.skyShader, "uSunColor");
        r.locSkySunGlow = GetShaderLocation(r.skyShader, "uSunGlow");
        r.locSkySunIntensity = GetShaderLocation(r.skyShader, "uSunIntensity");
        r.locSkyMoonIntensity = GetShaderLocation(r.skyShader, "uMoonIntensity");
        r.skyDomeModel.materials[0].shader = r.skyShader;
    }

    r.terrain = TerrainInit(r.solarShader, r.useSolarShader);
    r.clouds = CloudRendererInit();
    InitStarfield(r.stars);

    return r;
}

static void DrawSkyDome(GameRenderer *r, const GameWorld *world, Camera3D cam) {
    if (r->useSkyShader) {
        SetShaderValue(r->skyShader, r->locSkyZenith, &world->tod.skyZenith, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->skyShader, r->locSkyMid, &world->tod.skyMid, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->skyShader, r->locSkyHorizon, &world->tod.skyHorizon, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->skyShader, r->locSkySunDir, &world->tod.sunDir, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->skyShader, r->locSkySunColor, &world->tod.sunColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->skyShader, r->locSkySunGlow, &world->tod.sunGlowColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->skyShader, r->locSkySunIntensity, &world->tod.sunIntensity, SHADER_UNIFORM_FLOAT);
        SetShaderValue(r->skyShader, r->locSkyMoonIntensity, &world->tod.moonIntensity, SHADER_UNIFORM_FLOAT);
    }

    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    DrawModelEx(r->skyDomeModel, cam.position, (Vector3){ 0, 1, 0 }, 0.0f, (Vector3){ 820.0f, 820.0f, 820.0f }, WHITE);

    if (world->tod.starAlpha > 0.02f) {
        for (int i = 0; i < MAX_STARS; i++) {
            const SkyStar *s = &r->stars[i];
            float twinkle = 0.72f + 0.28f * sinf(world->elapsed * 2.4f + s->phase);
            unsigned char a = (unsigned char)(Clamp(world->tod.starAlpha * s->brightness * twinkle, 0.0f, 1.0f) * 245.0f);
            Vector3 sp = Vector3Add(cam.position, Vector3Scale(s->dir, 740.0f));
            DrawSphere(sp, s->size * 1.05f, (Color){ 232, 240, 255, a });
        }
    }

    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

static void DrawSamMissile(GameRenderer *r, const SamMissile *m, float t) {
    Vector3 dir = Vector3Normalize(m->vel);
    float yaw = atan2f(dir.x, dir.z);
    float pitch = -asinf(Clamp(dir.y, -0.99f, 0.99f));
    Matrix rot = MatrixRotateXYZ((Vector3){ pitch, yaw, 0.0f });
    Matrix base = MatrixMultiply(rot, MatrixTranslate(m->pos.x, m->pos.y, m->pos.z));

    Color bodyCol = (Color){ 216, 222, 230, 255 };
    Color noseCol = (Color){ 185, 42, 42, 255 };
    Color finCol  = (Color){ 64, 72, 84, 255 };

    // Missile fuselage tube
    r->cubeModel.transform = MatrixMultiply(MatrixScale(0.32f, 0.32f, 3.8f), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, bodyCol);

    // Pointed seeker nose cone
    Matrix noseRot = MatrixMultiply(MatrixRotateX(PI * 0.5f), MatrixTranslate(0.0f, 0.0f, 1.9f));
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.24f, 0.95f, 0.24f), noseRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, noseCol);

    // Cruciform stabilizing tail fins
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(1.15f, 0.06f, 0.65f), MatrixTranslate(0.0f, 0.0f, -1.45f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, finCol);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.06f, 1.15f, 0.65f), MatrixTranslate(0.0f, 0.0f, -1.45f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, finCol);

    // Glowing rocket motor plume
    float flicker = 0.85f + 0.15f * sinf(t * 72.0f + m->age * 20.0f);
    Vector3 exhaustPos = Vector3Transform((Vector3){ 0.0f, 0.0f, -2.15f }, base);
    rlDisableDepthMask();
    DrawSphere(exhaustPos, 0.65f * flicker, (Color){ 255, 138, 36, 210 });
    DrawSphere(exhaustPos, 0.34f * flicker, (Color){ 255, 248, 214, 245 });
    rlEnableDepthMask();

    r->cubeModel.transform = MatrixIdentity();
    r->coneModel.transform = MatrixIdentity();
}

static void DrawCounterMissile(GameRenderer *r, const CounterMissile *cm, float t) {
    Vector3 dir = Vector3Normalize(cm->vel);
    float yaw = atan2f(dir.x, dir.z);
    float pitch = -asinf(Clamp(dir.y, -0.99f, 0.99f));
    Matrix rot = MatrixRotateXYZ((Vector3){ pitch, yaw, 0.0f });
    Matrix base = MatrixMultiply(rot, MatrixTranslate(cm->pos.x, cm->pos.y, cm->pos.z));

    r->cubeModel.transform = MatrixMultiply(MatrixScale(0.22f, 0.22f, 2.6f), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, (Color){ 232, 240, 248, 255 });

    Matrix noseRot = MatrixMultiply(MatrixRotateX(PI * 0.5f), MatrixTranslate(0.0f, 0.0f, 1.35f));
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.16f, 0.68f, 0.16f), noseRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, (Color){ 34, 211, 238, 255 });

    float flicker = 0.86f + 0.14f * sinf(t * 80.0f + cm->age * 24.0f);
    Vector3 exhaustPos = Vector3Transform((Vector3){ 0.0f, 0.0f, -1.45f }, base);
    rlDisableDepthMask();
    DrawSphere(exhaustPos, 0.46f * flicker, (Color){ 56, 189, 248, 215 });
    DrawSphere(exhaustPos, 0.24f * flicker, (Color){ 240, 252, 255, 250 });
    rlEnableDepthMask();

    r->cubeModel.transform = MatrixIdentity();
    r->coneModel.transform = MatrixIdentity();
}

static void DrawProceduralJF17(GameRenderer *r, Vector3 pos, float roll, float pitch, float yaw, bool afterburner, float navLight, float t) {
    Matrix rot = MatrixRotateXYZ((Vector3){ pitch, yaw, roll });
    Matrix base = MatrixMultiply(rot, MatrixTranslate(pos.x, pos.y, pos.z));

    Color hullLight = (Color){ 134, 144, 156, 255 };
    Color hullMid   = (Color){ 96, 106, 118, 255 };
    Color darkGrey  = (Color){ 52, 60, 72, 255 };
    Color canopyCol = (Color){ 24, 44, 72, 255 };
    Color pafGreen  = (Color){ 24, 96, 56, 255 };

    // Main fuselage
    r->cubeModel.transform = MatrixMultiply(MatrixScale(0.76f, 0.44f, 4.75f), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);

    // Dorsal avionics spine
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.34f, 0.22f, 2.7f), MatrixTranslate(0.0f, 0.28f, 0.28f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Pointed radome nose cone & pitot probe
    Matrix noseRot = MatrixMultiply(MatrixRotateX(-PI * 0.5f), MatrixTranslate(0.0f, 0.0f, -2.35f));
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.38f, 1.72f, 0.38f), noseRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, darkGrey);

    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.03f, 0.03f, 0.55f), MatrixTranslate(0.0f, 0.0f, -4.18f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);

    // Tinted teardrop bubble canopy
    r->sphereModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.30f, 0.26f, 0.98f), MatrixTranslate(0.0f, 0.30f, -1.12f)), base);
    DrawModel(r->sphereModel, (Vector3){ 0 }, 1.0f, canopyCol);

    // DSI side air intakes & LERX strakes
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.30f, 0.32f, 1.75f), MatrixTranslate(-0.48f, -0.02f, -0.52f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.30f, 0.32f, 1.75f), MatrixTranslate(0.48f, -0.02f, -0.52f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Cropped-delta main wings (inner + outer sweep)
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(3.15f, 0.08f, 1.95f), MatrixTranslate(0.0f, -0.04f, 0.35f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(5.15f, 0.065f, 1.02f), MatrixTranslate(0.0f, -0.04f, 0.88f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullLight);

    // Centerline drop tank, twin ventral strakes, & wingtip missile rails
    r->sphereModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.18f, 0.16f, 1.15f), MatrixTranslate(0.0f, -0.30f, 0.15f)), base);
    DrawModel(r->sphereModel, (Vector3){ 0 }, 1.0f, hullMid);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.05f, 0.24f, 0.82f), MatrixTranslate(-0.34f, -0.24f, 1.55f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, darkGrey);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.05f, 0.24f, 0.82f), MatrixTranslate(0.34f, -0.24f, 1.55f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, darkGrey);

    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.10f, 0.10f, 1.65f), MatrixTranslate(-2.60f, -0.03f, 0.78f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, darkGrey);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.10f, 0.10f, 1.65f), MatrixTranslate(2.60f, -0.03f, 0.78f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, darkGrey);

    // Underwing anti-missile interceptor pods (port & starboard)
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.14f, 0.14f, 1.65f), MatrixTranslate(-1.45f, -0.22f, 0.45f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, (Color){ 214, 224, 236, 255 });
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.14f, 0.14f, 1.65f), MatrixTranslate(1.45f, -0.22f, 0.45f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, (Color){ 214, 224, 236, 255 });

    // Horizontal stabilators
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(2.75f, 0.06f, 0.82f), MatrixTranslate(0.0f, -0.02f, 2.06f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);

    // Vertical tail fin with PAF crest stripe
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.09f, 1.38f, 1.28f), MatrixTranslate(0.0f, 0.80f, 1.72f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, hullMid);
    r->cubeModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.105f, 0.28f, 0.44f), MatrixTranslate(0.0f, 1.08f, 1.78f)), base);
    DrawModel(r->cubeModel, (Vector3){ 0 }, 1.0f, pafGreen);

    // RD-93 convergent-divergent exhaust nozzle
    Matrix nozzleRot = MatrixMultiply(MatrixRotateX(PI * 0.5f), MatrixTranslate(0.0f, 0.0f, 2.25f));
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.33f, 0.40f, 0.33f), nozzleRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, (Color){ 38, 42, 50, 255 });

    // Afterburner plume & Mach diamond core
    float pulse = 0.88f + sinf(t * 54.0f) * 0.12f;
    float flameLen = afterburner ? (2.55f * pulse) : (0.85f * pulse);
    Color flameOuter = afterburner ? (Color){ 255, 146, 34, 225 } : (Color){ 92, 188, 255, 180 };
    Matrix flameRot = MatrixMultiply(MatrixRotateX(PI * 0.5f), MatrixTranslate(0.0f, 0.0f, 2.38f));

    rlDisableDepthMask();
    r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.26f, flameLen, 0.26f), flameRot), base);
    DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, flameOuter);
    if (afterburner) {
        r->coneModel.transform = MatrixMultiply(MatrixMultiply(MatrixScale(0.13f, flameLen * 0.65f, 0.13f), flameRot), base);
        DrawModel(r->coneModel, (Vector3){ 0 }, 1.0f, (Color){ 255, 246, 210, 245 });
    }

    // Compact, crisp aviation navigation lights (stronger at dusk/night)
    if (navLight > 0.05f) {
        float strobe = (sinf(t * 8.5f) > 0.62f) ? 1.0f : 0.22f;
        unsigned char a = (unsigned char)(Clamp(navLight * 0.92f, 0.0f, 1.0f) * 255.0f);
        unsigned char sa = (unsigned char)(Clamp(navLight * strobe, 0.0f, 1.0f) * 255.0f);
        Vector3 portTip = Vector3Transform((Vector3){ -2.62f, -0.02f, 0.82f }, base);
        Vector3 stbdTip = Vector3Transform((Vector3){  2.62f, -0.02f, 0.82f }, base);
        Vector3 tailTop = Vector3Transform((Vector3){  0.00f,  1.50f, 1.92f }, base);
        DrawSphere(portTip, 0.075f, (Color){ 255, 52, 52, a });
        DrawSphere(stbdTip, 0.075f, (Color){ 52, 255, 118, a });
        DrawSphere(tailTop, 0.068f, (Color){ 245, 250, 255, sa });
    }
    rlEnableDepthMask();

    r->cubeModel.transform = MatrixIdentity();
    r->coneModel.transform = MatrixIdentity();
    r->sphereModel.transform = MatrixIdentity();
}

void RendererDraw(GameRenderer *r, const GameWorld *world) {
    int w = GetScreenWidth();
    int h = GetScreenHeight();

    TerrainUpdate(&r->terrain, world->worldOffsetZ);

    float speedNorm = Clamp((world->speedKmh - SPEED_MIN_KMH) / (SPEED_MAX_KMH - SPEED_MIN_KMH), 0.0f, 1.0f);
    float fov = 62.0f + speedNorm * 15.0f + (world->afterburnerActive ? 5.0f : 0.0f);

    Vector3 camPos = world->camPos;
    if (world->shakeTimer > 0.0f) {
        float mag = world->shakeTimer * 0.65f;
        camPos.x += ((float)GetRandomValue(-100, 100) / 100.0f) * mag;
        camPos.y += ((float)GetRandomValue(-100, 100) / 100.0f) * mag;
    }

    Camera3D cam = { 0 };
    cam.position = camPos;
    cam.target = world->camTarget;
    cam.up = (Vector3){ sinf(world->camRoll), cosf(world->camRoll), 0.0f };
    cam.fovy = fov;
    cam.projection = CAMERA_PERSPECTIVE;

    if (r->useSolarShader) {
        SetShaderValue(r->solarShader, r->locSunDir, &world->tod.sunDir, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->solarShader, r->locSunColor, &world->tod.sunColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->solarShader, r->locAmbientColor, &world->tod.ambientColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->solarShader, r->locCamPos, &cam.position, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->solarShader, r->locFogColor, &world->tod.fogColor, SHADER_UNIFORM_VEC3);
        SetShaderValue(r->solarShader, r->locFogStart, &world->tod.fogStart, SHADER_UNIFORM_FLOAT);
        SetShaderValue(r->solarShader, r->locFogEnd, &world->tod.fogEnd, SHADER_UNIFORM_FLOAT);
        SetShaderValue(r->solarShader, r->locSunIntensity, &world->tod.sunIntensity, SHADER_UNIFORM_FLOAT);
        SetShaderValue(r->solarShader, r->locTime, &world->elapsed, SHADER_UNIFORM_FLOAT);
    }

    Color clearCol = {
        (unsigned char)(Clamp(world->tod.skyZenith.x, 0.0f, 1.0f) * 255.0f),
        (unsigned char)(Clamp(world->tod.skyZenith.y, 0.0f, 1.0f) * 255.0f),
        (unsigned char)(Clamp(world->tod.skyZenith.z, 0.0f, 1.0f) * 255.0f),
        255
    };

    BeginDrawing();
        ClearBackground(clearCol);

        BeginMode3D(cam);
            DrawSkyDome(r, world, cam);
            TerrainDraw(&r->terrain);

            // Ridge-launched heat-seeking SAM missiles
            for (int i = 0; i < MAX_MISSILES; i++) {
                if (world->missiles[i].active) {
                    DrawSamMissile(r, &world->missiles[i], world->elapsed);
                }
            }

            // JF-17 active-defense anti-missile interceptors
            for (int i = 0; i < MAX_INTERCEPTORS; i++) {
                if (world->interceptors[i].active) {
                    DrawCounterMissile(r, &world->interceptors[i], world->elapsed);
                }
            }

            // Playable JF-17 Thunder flying physically inside the 3D world
            if (world->state != STATE_CRASHED) {
                float vib = (world->afterburnerActive ? 0.055f : 0.018f) * sinf(world->elapsed * 58.0f);
                Vector3 jetPos = { world->playerPos.x, world->playerPos.y + vib, world->playerPos.z };

                if (r->hasExternalJet) {
                    r->jetModel.transform = MatrixRotateXYZ((Vector3){ world->pitchAngle, world->yawAngle + PI, world->bankAngle });
                    DrawModel(r->jetModel, jetPos, 0.35f, WHITE);
                } else {
                    DrawProceduralJF17(r, jetPos, world->bankAngle, world->pitchAngle, world->yawAngle, world->afterburnerActive, world->tod.navLightIntensity, world->elapsed);
                }
            }

            // Incandescent IR countermeasure flares
            rlDisableDepthMask();
            for (int i = 0; i < MAX_FLARES; i++) {
                const CounterFlare *f = &world->flares[i];
                if (!f->active) continue;
                float fade = Clamp(f->life / f->maxLife, 0.0f, 1.0f);
                DrawSphere(f->pos, 0.72f * fade, (Color){ 255, 168, 48, (unsigned char)(fade * 175.0f) });
                DrawSphere(f->pos, 0.34f * fade, (Color){ 255, 252, 226, (unsigned char)(fade * 255.0f) });
            }
            rlEnableDepthMask();

            // Dynamic 3D multi-layered volumetric clouds (surround & obscure aircraft naturally)
            CloudRendererDraw(&r->clouds, world, cam);

            // Smoke trails, wingtip vortices, and crash debris particles
            rlDisableDepthMask();
            for (int i = 0; i < MAX_PARTICLES; i++) {
                const Particle *p = &world->particles[i];
                if (!p->active) continue;
                Color c = p->color;
                c.a = (unsigned char)(Clamp(p->life / p->maxLife, 0.0f, 1.0f) * (float)c.a);
                DrawSphere(p->pos, p->size * 0.55f, c);
            }
            rlEnableDepthMask();
        EndMode3D();

        // Atmospheric mist veil when flying directly inside a dense cloud formation
        if (world->cloudImmersion > 0.02f) {
            Color mist = {
                (unsigned char)(Clamp(world->tod.cloudLitColor.x, 0.0f, 1.0f) * 255.0f),
                (unsigned char)(Clamp(world->tod.cloudLitColor.y, 0.0f, 1.0f) * 255.0f),
                (unsigned char)(Clamp(world->tod.cloudLitColor.z, 0.0f, 1.0f) * 255.0f),
                (unsigned char)(Clamp(world->cloudImmersion * 0.48f, 0.0f, 0.48f) * 255.0f)
            };
            DrawRectangle(0, 0, w, h, mist);
        }

#if !defined(PLATFORM_WEB) && !defined(__EMSCRIPTEN__)
        DrawText(TextFormat("%d KM/H", (int)(world->displaySpeedKmh + 0.5f)), w - 190, h - 54, 28, (Color){ 34, 211, 238, 255 });
#endif
    EndDrawing();
}

void RendererUnload(GameRenderer *r) {
    TerrainUnload(&r->terrain);
    CloudRendererUnload(&r->clouds);
    if (r->hasExternalJet) UnloadModel(r->jetModel);
    UnloadModel(r->skyDomeModel);
    UnloadModel(r->coneModel);
    UnloadModel(r->cubeModel);
    UnloadModel(r->sphereModel);
    if (r->useSolarShader) UnloadShader(r->solarShader);
    if (r->useSkyShader) UnloadShader(r->skyShader);
}
