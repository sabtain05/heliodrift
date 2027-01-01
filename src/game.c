#include "game.h"
#include "storage.h"
#include "time_of_day.h"
#include "clouds.h"
#include "terrain.h"
#include "raymath.h"
#include <math.h>

static float RandRange(float minV, float maxV) {
    return minV + ((float)GetRandomValue(0, 10000) / 10000.0f) * (maxV - minV);
}

static void SpawnParticle(GameWorld *w, Vector3 pos, Vector3 vel, float maxLife, float size, Color color) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &w->particles[i];
        if (p->active) continue;
        p->active = true;
        p->pos = pos;
        p->vel = vel;
        p->maxLife = maxLife;
        p->life = maxLife;
        p->size = size;
        p->color = color;
        return;
    }
}

static void SpawnBurst(GameWorld *w, Vector3 origin, int count, float spread, float maxSize) {
    for (int i = 0; i < count; i++) {
        Vector3 vel = { RandRange(-spread, spread), RandRange(-spread * 0.7f, spread), RandRange(-spread, spread) };
        Color c = (i % 3 == 0) ? (Color){ 255, 244, 200, 255 } : ((i % 2 == 0) ? COLOR_HAZARD_AMBER : COLOR_HAZARD_RED);
        SpawnParticle(w, origin, vel, RandRange(0.35f, 0.95f), RandRange(0.45f, maxSize), c);
    }
}

static void SpawnExplosion(GameWorld *w, Vector3 origin) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &w->particles[i];
        p->active = true;
        p->pos = origin;
        p->vel = (Vector3){ RandRange(-26.0f, 26.0f), RandRange(-18.0f, 26.0f), RandRange(-24.0f, 24.0f) };
        p->maxLife = RandRange(0.45f, 1.25f);
        p->life = p->maxLife;
        p->size = RandRange(0.45f, 1.45f);
        p->color = (i % 3 == 0) ? (Color){ 255, 240, 190, 255 } : ((i % 2 == 0) ? COLOR_HAZARD_AMBER : COLOR_HAZARD_RED);
    }
}

static void TriggerCrash(GameWorld *w, CrashReason reason) {
    w->state = STATE_CRASHED;
    w->crashReason = reason;
    w->crashJustHappened = true;
    w->shakeTimer = 0.78f;
    w->terrainWarning = 0.0f;
    w->missileAlert = 0.0f;
    SpawnExplosion(w, w->playerPos);
}

static Vector3 GetJetBurnerPos(const GameWorld *w) {
    Matrix rot = MatrixRotateXYZ((Vector3){ w->pitchAngle, w->yawAngle, w->bankAngle });
    return Vector3Add(w->playerPos, Vector3Transform((Vector3){ 0.0f, 0.0f, 2.38f }, rot));
}

static void SpawnSamMissile(GameWorld *w) {
    for (int i = 0; i < MAX_MISSILES; i++) {
        SamMissile *m = &w->missiles[i];
        if (m->active) continue;
        float side = (GetRandomValue(0, 1) == 0) ? -1.0f : 1.0f;
        float launchX = Clamp(w->playerPos.x + side * RandRange(34.0f, 82.0f), -98.0f, 98.0f);
        float launchZ = -RandRange(320.0f, 410.0f);
        float ridgeY = TerrainSampleHeight(launchX, -w->worldOffsetZ + launchZ);
        float launchY = fmaxf(ridgeY + 4.5f, RandRange(8.0f, 34.0f));

        m->active = true;
        m->tracking = true;
        m->decoyed = false;
        m->decoyFlareIdx = -1;
        m->age = 0.0f;
        m->turnRate = 3.2f + w->difficulty * 1.15f;
        m->pos = (Vector3){ launchX, launchY, launchZ };

        Vector3 burner = GetJetBurnerPos(w);
        Vector3 toBurner = Vector3Normalize(Vector3Subtract(burner, m->pos));
        float missileSpeed = 96.0f + w->difficulty * 26.0f;
        m->vel = Vector3Scale(toBurner, missileSpeed);
        return;
    }
}

static void DeployCounterFlares(GameWorld *w) {
    if (w->flareCooldown > 0.0f) return;
    w->flareCooldown = FLARE_COOLDOWN_SEC;
    w->flareJustFired = true;

    int firstFlareIdx = -1;
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < MAX_FLARES; i++) {
            CounterFlare *f = &w->flares[i];
            if (f->active) continue;
            float spreadX = (k == 0) ? -16.0f : ((k == 1) ? 16.0f : RandRange(-6.0f, 6.0f));
            f->active = true;
            f->pos = (Vector3){ w->playerPos.x, w->playerPos.y - 0.5f, w->playerPos.z + 1.8f };
            f->vel = (Vector3){ spreadX, RandRange(-7.5f, -3.5f), RandRange(4.0f, 9.5f) };
            f->maxLife = RandRange(2.1f, 2.7f);
            f->life = f->maxLife;
            if (firstFlareIdx < 0) firstFlareIdx = i;
            break;
        }
    }

    // Decoy heat-seeking SAMs onto the freshly ejected hot magnesium flares
    for (int i = 0; i < MAX_MISSILES; i++) {
        SamMissile *m = &w->missiles[i];
        if (!m->active || !m->tracking) continue;
        float dist = Vector3Distance(w->playerPos, m->pos);
        if (dist < 320.0f) {
            m->tracking = false;
            m->decoyed = true;
            m->decoyFlareIdx = firstFlareIdx;
        }
    }
}

static void FireAntiMissile(GameWorld *w) {
    if (w->interceptorCooldown > 0.0f) return;
    w->interceptorCooldown = INTERCEPTOR_COOLDOWN_SEC;
    w->interceptorJustFired = true;

    // Pick closest active tracking SAM as primary intercept target
    int bestTarget = -1;
    float bestDist = 1e9f;
    for (int i = 0; i < MAX_MISSILES; i++) {
        if (!w->missiles[i].active || !w->missiles[i].tracking) continue;
        float d = Vector3Distance(w->playerPos, w->missiles[i].pos);
        if (d < bestDist) {
            bestDist = d;
            bestTarget = i;
        }
    }

    for (int i = 0; i < MAX_INTERCEPTORS; i++) {
        CounterMissile *cm = &w->interceptors[i];
        if (cm->active) continue;
        float wingSign = (w->interceptorWingSide == 0) ? -1.0f : 1.0f;
        w->interceptorWingSide = 1 - w->interceptorWingSide;

        Matrix rot = MatrixRotateXYZ((Vector3){ w->pitchAngle, w->yawAngle, w->bankAngle });
        Vector3 launchOff = Vector3Transform((Vector3){ wingSign * 1.45f, -0.26f, 0.35f }, rot);
        cm->active = true;
        cm->age = 0.0f;
        cm->targetMissileIdx = bestTarget;
        cm->pos = Vector3Add(w->playerPos, launchOff);

        Vector3 dir = (bestTarget >= 0)
            ? Vector3Normalize(Vector3Subtract(w->missiles[bestTarget].pos, cm->pos))
            : (Vector3){ 0.0f, 0.0f, -1.0f };
        cm->vel = Vector3Scale(dir, 225.0f);
        return;
    }
}

static void InitEnvironment(GameWorld *w) {
    CloudsInitWorld(w);
    for (int i = 0; i < MAX_MISSILES; i++) {
        w->missiles[i].active = false;
    }
    for (int i = 0; i < MAX_FLARES; i++) {
        w->flares[i].active = false;
    }
    for (int i = 0; i < MAX_INTERCEPTORS; i++) {
        w->interceptors[i].active = false;
    }
    for (int i = 0; i < MAX_PARTICLES; i++) {
        w->particles[i].active = false;
    }
}

void GameInit(GameWorld *w) {
    *w = (GameWorld){ 0 };
    w->state = STATE_TITLE;
    w->crashReason = CRASH_NONE;
    w->playerPos = (Vector3){ 0.0f, 28.0f, 0.0f };
    w->speedKmh = SPEED_CRUISE_KMH;
    w->targetSpeedKmh = SPEED_CRUISE_KMH;
    w->displaySpeedKmh = SPEED_CRUISE_KMH;
    w->camPos = (Vector3){ 0.0f, 32.0f, 14.5f };
    w->camTarget = (Vector3){ 0.0f, 28.0f, -45.0f };
    w->camRoll = 0.0f;
    TimeOfDayInit(&w->tod);
    InitEnvironment(w);
}

void GameStartRun(GameWorld *w) {
    w->state = STATE_PLAYING;
    w->crashReason = CRASH_NONE;
    w->playerPos = (Vector3){ 0.0f, 28.0f, 0.0f };
    w->playerVel = (Vector3){ 0.0f, 0.0f, 0.0f };
    w->speedKmh = SPEED_CRUISE_KMH;
    w->targetSpeedKmh = SPEED_CRUISE_KMH;
    w->displaySpeedKmh = SPEED_CRUISE_KMH;
    w->bankAngle = 0.0f;
    w->pitchAngle = 0.0f;
    w->yawAngle = 0.0f;
    w->camRoll = 0.0f;
    w->distance = 0.0f;
    w->difficulty = 0.0f;
    w->shakeTimer = 0.0f;
    w->cloudImmersion = 0.0f;
    w->terrainWarning = 0.0f;
    w->missileAlert = 0.0f;
    w->flareCooldown = 0.0f;
    w->interceptorCooldown = 0.0f;
    w->missileSpawnTimer = 2.6f;
    w->trailTimer = 0.0f;
    w->afterburnerActive = false;
    w->flareJustFired = false;
    w->interceptorJustFired = false;
    w->interceptJustHappened = false;
    w->crashJustHappened = false;

    InitEnvironment(w);
}

void GameUpdate(GameWorld *w, float dt) {
    if (dt > 0.05f) dt = 0.05f;
    w->elapsed += dt;
    w->flareJustFired = false;
    w->interceptorJustFired = false;
    w->interceptJustHappened = false;
    w->crashJustHappened = false;
    TimeOfDayUpdate(&w->tod, dt);

    int hudAction = BridgePollAction();
    if (hudAction == 1 && (w->state == STATE_TITLE || w->state == STATE_CRASHED)) {
        GameStartRun(w);
        return;
    }
    if (hudAction == 2 || IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) {
        if (w->state == STATE_PLAYING) w->state = STATE_PAUSED;
        else if (w->state == STATE_PAUSED) w->state = STATE_PLAYING;
    }

    if (w->state == STATE_TITLE || w->state == STATE_CRASHED) {
        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            GameStartRun(w);
            return;
        }
    }

    if (w->state == STATE_PAUSED) return;

    float moveZ = w->speedKmh * SPEED_TO_WORLD * dt;
    if (w->state == STATE_CRASHED) moveZ *= 0.14f;

    w->worldOffsetZ += moveZ;
    CloudsUpdateWorld(w, moveZ, dt);

    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &w->particles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0.0f) {
            p->active = false;
            continue;
        }
        p->pos = Vector3Add(p->pos, Vector3Scale(p->vel, dt));
        p->pos.z += moveZ * 0.48f;
    }

    if (w->state == STATE_TITLE) {
        w->bankAngle = sinf(w->elapsed * 0.72f) * 0.24f;
        w->pitchAngle = cosf(w->elapsed * 0.55f) * 0.06f;
        w->yawAngle = -w->bankAngle * 0.18f;
        w->playerPos.x = sinf(w->elapsed * 0.36f) * 14.0f;
        w->playerPos.y = 30.0f + sinf(w->elapsed * 0.65f) * 3.0f;
        w->camPos = (Vector3){ w->playerPos.x * 0.78f - w->bankAngle * 3.0f, w->playerPos.y + 3.8f, 13.8f };
        w->camTarget = (Vector3){ w->playerPos.x, w->playerPos.y + 0.6f, -52.0f };
        w->camRoll = Lerp(w->camRoll, w->bankAngle * 0.22f, Clamp(dt * 4.0f, 0.0f, 1.0f));
        return;
    }

    if (w->state == STATE_CRASHED) {
        if (w->shakeTimer > 0.0f) w->shakeTimer -= dt;
        w->speedKmh = Lerp(w->speedKmh, 0.0f, Clamp(dt * 2.2f, 0.0f, 1.0f));
        w->displaySpeedKmh = Lerp(w->displaySpeedKmh, w->speedKmh, Clamp(dt * 6.0f, 0.0f, 1.0f));
        return;
    }

    // Active flight controls (keyboard + mobile touch)
    float steerX = (float)BridgeGetTouchX();
    float steerY = (float)BridgeGetTouchY();
    int throttle = BridgeGetTouchThrottle();

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) steerX -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) steerX += 1.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) steerY += 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) steerY -= 1.0f;

    if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) || IsKeyDown(KEY_E)) throttle = 1;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_Q)) throttle = -1;

    if (w->flareCooldown > 0.0f) {
        w->flareCooldown = fmaxf(0.0f, w->flareCooldown - dt);
    }
    if (w->interceptorCooldown > 0.0f) {
        w->interceptorCooldown = fmaxf(0.0f, w->interceptorCooldown - dt);
    }
    if (hudAction == 3 || IsKeyPressed(KEY_F)) {
        DeployCounterFlares(w);
    }
    if (hudAction == 4 || IsKeyPressed(KEY_X)) {
        FireAntiMissile(w);
    }

    steerX = Clamp(steerX, -1.0f, 1.0f);
    steerY = Clamp(steerY, -1.0f, 1.0f);

    w->difficulty = Clamp(w->distance / 9000.0f, 0.0f, 1.0f);
    float baseCruise = SPEED_CRUISE_KMH + w->difficulty * 220.0f;

    if (throttle > 0) {
        w->targetSpeedKmh = SPEED_MAX_KMH;
        w->afterburnerActive = true;
    } else if (throttle < 0) {
        w->targetSpeedKmh = SPEED_MIN_KMH;
        w->afterburnerActive = false;
    } else {
        w->targetSpeedKmh = baseCruise;
        w->afterburnerActive = false;
    }

    float accelRate = (w->targetSpeedKmh > w->speedKmh) ? 2.4f : 1.9f;
    w->speedKmh = Lerp(w->speedKmh, w->targetSpeedKmh, Clamp(dt * accelRate, 0.0f, 1.0f));
    w->displaySpeedKmh = Lerp(w->displaySpeedKmh, w->speedKmh, Clamp(dt * 8.0f, 0.0f, 1.0f));
    w->distance += moveZ;

    float latSpeed = 42.0f + w->difficulty * 10.0f;
    float vertSpeed = 29.0f + w->difficulty * 6.0f;
    w->playerVel.x = Lerp(w->playerVel.x, steerX * latSpeed, Clamp(dt * 6.8f, 0.0f, 1.0f));
    w->playerVel.y = Lerp(w->playerVel.y, steerY * vertSpeed, Clamp(dt * 6.8f, 0.0f, 1.0f));

    w->playerPos.x = Clamp(w->playerPos.x + w->playerVel.x * dt, -WORLD_MAX_X, WORLD_MAX_X);
    w->playerPos.y = Clamp(w->playerPos.y + w->playerVel.y * dt, WORLD_MIN_Y, WORLD_MAX_Y);

    w->bankAngle = Lerp(w->bankAngle, -steerX * 0.68f, Clamp(dt * 6.2f, 0.0f, 1.0f));
    w->pitchAngle = Lerp(w->pitchAngle, steerY * 0.35f, Clamp(dt * 6.2f, 0.0f, 1.0f));
    w->yawAngle = Lerp(w->yawAngle, -steerX * 0.16f, Clamp(dt * 5.0f, 0.0f, 1.0f));

    // Wingtip condensation vortices during high-G turns or boost flight
    w->trailTimer -= dt;
    if (w->trailTimer <= 0.0f && (fabsf(w->bankAngle) > 0.24f || w->afterburnerActive)) {
        w->trailTimer = 0.032f;
        Matrix rot = MatrixRotateXYZ((Vector3){ w->pitchAngle, w->yawAngle, w->bankAngle });
        Vector3 portTip = Vector3Add(w->playerPos, Vector3Transform((Vector3){ -2.58f, -0.02f, 0.92f }, rot));
        Vector3 stbdTip = Vector3Add(w->playerPos, Vector3Transform((Vector3){  2.58f, -0.02f, 0.92f }, rot));
        Color trailCol = (Color){ 235, 244, 255, 130 };
        SpawnParticle(w, portTip, (Vector3){ 0.0f, 0.0f, 6.0f }, 0.34f, 0.22f, trailCol);
        SpawnParticle(w, stbdTip, (Vector3){ 0.0f, 0.0f, 6.0f }, 0.34f, 0.22f, trailCol);
    }

    // Smooth cinematic third-person chase camera
    Vector3 desiredCamPos = {
        w->playerPos.x - w->bankAngle * 3.8f,
        w->playerPos.y + 3.8f - w->pitchAngle * 2.6f,
        13.2f + (w->afterburnerActive ? 1.8f : 0.0f)
    };
    Vector3 desiredTarget = {
        w->playerPos.x + steerX * 5.5f,
        w->playerPos.y + 0.9f + steerY * 3.4f,
        -52.0f
    };
    w->camPos = Vector3Lerp(w->camPos, desiredCamPos, Clamp(dt * 6.8f, 0.0f, 1.0f));
    w->camTarget = Vector3Lerp(w->camTarget, desiredTarget, Clamp(dt * 7.8f, 0.0f, 1.0f));
    w->camRoll = Lerp(w->camRoll, w->bankAngle * 0.24f, Clamp(dt * 5.5f, 0.0f, 1.0f));

    // Real Himalayan Terrain Collision (CFIT) & GPWS Proximity Warning
    float wz = -w->worldOffsetZ;
    float hCenter = TerrainSampleHeight(w->playerPos.x, wz);
    float hLeft = TerrainSampleHeight(w->playerPos.x - 2.4f, wz);
    float hRight = TerrainSampleHeight(w->playerPos.x + 2.4f, wz);
    float hAhead = TerrainSampleHeight(w->playerPos.x + w->playerVel.x * 0.18f, wz - 14.0f);
    float maxTerrainNow = fmaxf(hCenter, fmaxf(hLeft, hRight));
    float clearanceNow = w->playerPos.y - maxTerrainNow;
    float clearanceAhead = w->playerPos.y - hAhead;
    float minClearance = fminf(clearanceNow, clearanceAhead);

    if (clearanceNow <= 1.35f) {
        TriggerCrash(w, CRASH_TERRAIN);
        return;
    }

    float targetWarn = (minClearance < 12.0f) ? Clamp(1.0f - (minClearance - 1.35f) / 10.65f, 0.0f, 1.0f) : 0.0f;
    w->terrainWarning = Lerp(w->terrainWarning, targetWarn, Clamp(dt * 9.0f, 0.0f, 1.0f));

    // Update countermeasure flares
    for (int i = 0; i < MAX_FLARES; i++) {
        CounterFlare *f = &w->flares[i];
        if (!f->active) continue;
        f->life -= dt;
        if (f->life <= 0.0f) {
            f->active = false;
            continue;
        }
        f->vel.y -= 9.5f * dt;
        f->pos = Vector3Add(f->pos, Vector3Scale(f->vel, dt));
        f->pos.z += moveZ * 0.08f;
        SpawnParticle(w, f->pos, (Vector3){ RandRange(-1.5f, 1.5f), RandRange(-1.5f, 1.5f), 4.0f }, 0.28f, 0.36f, (Color){ 255, 226, 150, 175 });
    }

    // Update JF-17 anti-missile interceptors
    for (int i = 0; i < MAX_INTERCEPTORS; i++) {
        CounterMissile *cm = &w->interceptors[i];
        if (!cm->active) continue;
        cm->age += dt;

        // Re-acquire nearest tracking SAM if current target is gone
        if (cm->targetMissileIdx < 0 || !w->missiles[cm->targetMissileIdx].active) {
            int nextIdx = -1;
            float bestD = 1e9f;
            for (int j = 0; j < MAX_MISSILES; j++) {
                if (!w->missiles[j].active || !w->missiles[j].tracking) continue;
                float d = Vector3Distance(cm->pos, w->missiles[j].pos);
                if (d < bestD) { bestD = d; nextIdx = j; }
            }
            cm->targetMissileIdx = nextIdx;
        }

        if (cm->targetMissileIdx >= 0 && w->missiles[cm->targetMissileIdx].active) {
            SamMissile *tgt = &w->missiles[cm->targetMissileIdx];
            Vector3 desired = Vector3Normalize(Vector3Subtract(tgt->pos, cm->pos));
            Vector3 curDir = Vector3Normalize(cm->vel);
            Vector3 nextDir = Vector3Normalize(Vector3Lerp(curDir, desired, Clamp(dt * 10.5f, 0.0f, 1.0f)));
            cm->vel = Vector3Scale(nextDir, 235.0f);
        }

        cm->pos = Vector3Add(cm->pos, Vector3Scale(cm->vel, dt));
        SpawnParticle(w, cm->pos, (Vector3){ RandRange(-1.0f, 1.0f), RandRange(-1.0f, 1.0f), 2.0f }, 0.25f, 0.38f, (Color){ 165, 235, 255, 185 });

        // Check mid-air interception against any active SAM
        for (int j = 0; j < MAX_MISSILES; j++) {
            SamMissile *m = &w->missiles[j];
            if (!m->active) continue;
            if (Vector3Distance(cm->pos, m->pos) < 5.8f) {
                Vector3 boomPos = Vector3Scale(Vector3Add(cm->pos, m->pos), 0.5f);
                SpawnBurst(w, boomPos, 24, 22.0f, 1.45f);
                m->active = false;
                cm->active = false;
                w->interceptJustHappened = true;
                w->shakeTimer = fmaxf(w->shakeTimer, 0.24f);
                break;
            }
        }

        if (cm->age > 3.6f || cm->pos.z < -520.0f) {
            cm->active = false;
        }
    }

    // Spawn & update relentless IR heat-seeking SAM missiles
    w->missileSpawnTimer -= dt;
    if (w->missileSpawnTimer <= 0.0f) {
        SpawnSamMissile(w);
        w->missileSpawnTimer = Lerp(4.4f, 2.3f, w->difficulty) + RandRange(0.0f, 1.1f);
    }

    Vector3 burnerPos = GetJetBurnerPos(w);
    float heatMult = w->afterburnerActive ? 1.48f : 1.0f;
    float maxAlert = 0.0f;

    for (int i = 0; i < MAX_MISSILES; i++) {
        SamMissile *m = &w->missiles[i];
        if (!m->active) continue;
        m->age += dt;

        if (m->tracking) {
            // Relentless IR pursuit locked onto the JF-17's engine burner heat
            Vector3 desired = Vector3Normalize(Vector3Subtract(burnerPos, m->pos));
            float speed = Vector3Length(m->vel);
            float targetSpeed = (108.0f + w->difficulty * 26.0f) * (w->afterburnerActive ? 1.14f : 1.0f);
            speed = Lerp(speed, targetSpeed, Clamp(dt * 1.8f, 0.0f, 1.0f));
            Vector3 curDir = Vector3Normalize(m->vel);
            Vector3 nextDir = Vector3Normalize(Vector3Lerp(curDir, desired, Clamp(dt * m->turnRate * heatMult, 0.0f, 1.0f)));
            m->vel = Vector3Scale(nextDir, speed);
            m->pos = Vector3Add(m->pos, Vector3Scale(m->vel, dt));
        } else if (m->decoyed) {
            // Decoyed onto hot magnesium flare until detonation
            if (m->decoyFlareIdx >= 0 && m->decoyFlareIdx < MAX_FLARES && w->flares[m->decoyFlareIdx].active) {
                Vector3 fPos = w->flares[m->decoyFlareIdx].pos;
                Vector3 desired = Vector3Normalize(Vector3Subtract(fPos, m->pos));
                float speed = Vector3Length(m->vel);
                Vector3 curDir = Vector3Normalize(m->vel);
                Vector3 nextDir = Vector3Normalize(Vector3Lerp(curDir, desired, Clamp(dt * 6.0f, 0.0f, 1.0f)));
                m->vel = Vector3Scale(nextDir, speed);
                m->pos = Vector3Add(m->pos, Vector3Scale(m->vel, dt));
                if (Vector3Distance(m->pos, fPos) < 4.5f) {
                    SpawnBurst(w, m->pos, 18, 16.0f, 1.15f);
                    w->flares[m->decoyFlareIdx].active = false;
                    m->active = false;
                    w->interceptJustHappened = true;
                    continue;
                }
            } else {
                m->pos = Vector3Add(m->pos, Vector3Scale(m->vel, dt));
                m->pos.z += moveZ * 0.35f;
                if (m->pos.z > 65.0f || m->age > 10.0f) {
                    m->active = false;
                    continue;
                }
            }
        }

        m->pos = Vector3Add(m->pos, Vector3Scale(m->vel, dt));
        m->pos.z += moveZ * 0.35f;

        // Missile rocket smoke trail
        if (((int)(m->age * 45.0f) % 2) == 0) {
            SpawnParticle(w, m->pos, (Vector3){ RandRange(-1.2f, 1.2f), RandRange(-1.2f, 1.2f), 2.0f }, 0.42f, 0.55f, (Color){ 228, 232, 240, 165 });
        }

        float dist = Vector3Distance(w->playerPos, m->pos);
        if (m->tracking && m->pos.z < 6.0f) {
            float alert = Clamp(1.15f - dist / 340.0f, 0.25f, 1.0f);
            if (alert > maxAlert) maxAlert = alert;
        }

        if (dist < 3.25f) {
            m->active = false;
            TriggerCrash(w, CRASH_MISSILE);
            return;
        }

        if (m->pos.z > 42.0f || m->age > 9.0f) {
            m->active = false;
        }
    }

    w->missileAlert = Lerp(w->missileAlert, maxAlert, Clamp(dt * 8.0f, 0.0f, 1.0f));
}
