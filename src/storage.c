#include "storage.h"
#include <time.h>

#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>

#if defined(__EMSCRIPTEN__) && ((__EMSCRIPTEN_major__ < 3) || (__EMSCRIPTEN_major__ == 3 && __EMSCRIPTEN_minor__ == 1 && __EMSCRIPTEN_tiny__ < 51))
void *glfwSetWindowContentScaleCallback(void *window, void *callback) {
    (void)window;
    (void)callback;
    return (void *)0;
}
#endif

EM_JS(void, js_update_hud, (int kmh, int altMeters, int state, int afterburner, int hour, int minute, int phase, int warnFlags, int flareReady, int interceptorReady, int crashReason), {
    if (window.HelioHUD && window.HelioHUD.update) {
        window.HelioHUD.update(kmh, altMeters, state, afterburner, hour, minute, phase, warnFlags, flareReady, interceptorReady, crashReason);
    }
});

EM_JS(int, js_poll_action, (void), {
    if (window.HelioHUD && window.HelioHUD.pollAction) {
        return window.HelioHUD.pollAction();
    }
    return 0;
});

EM_JS(int, js_get_touch_x, (void), {
    if (window.HelioHUD && window.HelioHUD.getTouchX) return window.HelioHUD.getTouchX();
    return 0;
});

EM_JS(int, js_get_touch_y, (void), {
    if (window.HelioHUD && window.HelioHUD.getTouchY) return window.HelioHUD.getTouchY();
    return 0;
});

EM_JS(int, js_get_touch_throttle, (void), {
    if (window.HelioHUD && window.HelioHUD.getTouchThrottle) return window.HelioHUD.getTouchThrottle();
    return 0;
});

EM_JS(double, js_get_local_hours, (void), {
    if (window.HelioHUD && window.HelioHUD.getDebugHour) {
        var dbg = window.HelioHUD.getDebugHour();
        if (dbg !== null && !isNaN(dbg)) return dbg;
    }
    var now = new Date();
    try {
        var tz = Intl.DateTimeFormat().resolvedOptions().timeZone || "";
        if (tz === "Asia/Karachi") {
            var parts = new Intl.DateTimeFormat("en-GB", {
                timeZone: "Asia/Karachi",
                hour: "2-digit",
                minute: "2-digit",
                second: "2-digit",
                hour12: false
            }).formatToParts(now);
            var hh = 0, mm = 0, ss = 0;
            for (var i = 0; i < parts.length; i++) {
                if (parts[i].type === "hour") hh = parseInt(parts[i].value, 10) % 24;
                if (parts[i].type === "minute") mm = parseInt(parts[i].value, 10);
                if (parts[i].type === "second") ss = parseInt(parts[i].value, 10);
            }
            return hh + mm / 60.0 + ss / 3600.0;
        }
    } catch (e) {}
    return now.getHours() + now.getMinutes() / 60.0 + now.getSeconds() / 3600.0;
});
#endif

void BridgeUpdateHUD(const GameWorld *world) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    int kmh = (int)(world->displaySpeedKmh + 0.5f);
    int alt = 3200 + (int)(world->playerPos.y * 68.0f);
    int warnFlags = 0;
    if (world->terrainWarning > 0.30f) warnFlags |= 1;
    if (world->missileAlert > 0.25f) warnFlags |= 2;
    int flareReady = (world->flareCooldown <= 0.01f) ? 1 : 0;
    int interceptorReady = (world->interceptorCooldown <= 0.01f) ? 1 : 0;
    js_update_hud(kmh, alt, (int)world->state, world->afterburnerActive ? 1 : 0,
                  world->tod.hour, world->tod.minute, (int)world->tod.phase,
                  warnFlags, flareReady, interceptorReady, (int)world->crashReason);
#else
    (void)world;
#endif
}

int BridgePollAction(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_poll_action();
#else
    return 0;
#endif
}

int BridgeGetTouchX(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_get_touch_x();
#else
    return 0;
#endif
}

int BridgeGetTouchY(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_get_touch_y();
#else
    return 0;
#endif
}

int BridgeGetTouchThrottle(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return js_get_touch_throttle();
#else
    return 0;
#endif
}

float BridgeGetLocalHours(void) {
#if defined(PLATFORM_WEB) || defined(__EMSCRIPTEN__)
    return (float)js_get_local_hours();
#else
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    if (!lt) return 12.0f;
    return (float)lt->tm_hour + (float)lt->tm_min / 60.0f + (float)lt->tm_sec / 3600.0f;
#endif
}
