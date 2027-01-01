# HELIODRIFT

A dynamic 3D open-world JF-17 Thunder flight experience across the Himalayas, built in C, Raylib, GLSL shaders, and Emscripten WebAssembly, deployed on Vercel.

## Features

- **Playable 3D JF-17 Thunder:** Multi-part procedural 3D JF-17 Thunder in PAF gunmetal-grey livery (pointed radome & pitot probe, bubble canopy, DSI side intakes, swept cropped-delta wings, centerline drop tank, PAF tail crest, RD-93 nozzle, pulsing afterburner plume, and dusk/night navigation lights), with optional `assets/models/jf17.glb` support.
- **Streaming 3D Himalayan Environment:** Procedural mountain range generated with 4-octave ridged multifractal FBM, domain warping, irregular snow-covered peaks, glacial basins, and a winding valley river—enhanced with world-space granite strata and alpine snow grain in GLSL (`assets/shaders/solar_aero.fs`).
- **Real-Time Local Time-of-Day System:** Automatically syncs sky, sun/moon trajectory, lighting, fog, clouds, and night stars to the player's actual local clock (`Asia/Karachi` / UTC+05:00 aware via JavaScript-to-C bridge), transitioning smoothly without reloading across:
  - **Morning (05:00–10:59):** Soft golden sunrise, light-blue sky, morning valley mist, and warm mountain shadows.
  - **Noon (11:00–15:59):** Bright cerulean Himalayan sky, crisp daylight, clear long-range visibility, and bright white clouds.
  - **Evening (16:00–18:59):** Golden-hour amber/orange horizon, warm sunset cloud illumination, and dramatic mountain shadows.
  - **Night (19:00–04:59):** Deep navy sky, moonlight, twinkling 3D starfield, dark Himalayan silhouettes, and glowing aircraft navigation lights.
- **Dynamic 3D Volumetric Clouds:** Three altitude layers of multi-puff billowy clouds (`src/clouds.c`, `assets/shaders/cloud.fs`) with procedural radial-noise textures, directional sun/moon scattering, back-to-front depth sorting, and atmospheric mist immersion when flying through cloud formations.
- **Cinematic Chase Camera & Realistic Flight Hazards:** Smooth third-person chase camera with banking roll, pitch response, dynamic boost FOV, high-G wingtip condensation trails, true Himalayan **Terrain Collision (CFIT)** with GPWS `PULL UP` warnings, and relentless **IR Heat-Seeking SAM Missiles** that chase your jet's burner heat until decoyed by **Flares** (`F` / `FLARE`) or shot down mid-air by your JF-17's **Anti-Missile Interceptors** (`X` / `INTERCEPT`).
- **44.1 kHz Multi-Layered Fighter Jet & Cockpit Audio:** Synthesized RD-93 style turbofan exhaust, high-pressure compressor turbine whine, deep boost reheat roar, high-altitude canopy wind, RWR heat-seeker lock tones, GPWS terrain alerts, flare ejection pops, anti-missile launch whoosh, and mid-air interception/crash boom SFX (with optional external `.ogg` asset support).
- **Clean Aviation HUD:** Real-time airspeed in `KM/H`, altitude in meters, `BOOST` indicator, flare and anti-missile readiness readouts, GPWS/RWR warning banners, and live local time/phase badge—with no score counter, cones, or tunnel.

## Controls

| Action | Desktop | Mobile |
| :--- | :--- | :--- |
| Pitch & Bank (Steer) | `W` `A` `S` `D` or Arrow Keys | Touch & Drag Screen |
| Engine Boost (Afterburner) | `Shift` or `E` | Hold `BOOST` Button |
| Airbrake (Decelerate) | `Ctrl` or `Q` | Hold `BRAKE` Button |
| Deploy Countermeasure Flares | `F` | Tap `FLARE` Button |
| Fire Anti-Missile Interceptor | `X` | Tap `INTERCEPT` Button |
| Pause / Resume | `P` or `Esc` | Tap `PAUSE` Button |
| Launch / Relaunch | `Space` / `Enter` / Click | Tap Action Button |

## Build for Web (Emscripten)

### Linux / macOS

```bash
RAYLIB_WEB_DIR=/path/to/raylib/src ./build.sh
```

### Windows (PowerShell)

```powershell
.\build.ps1 -RaylibWebDir "C:\raylib-web\src"
```

### Preview Locally

```bash
npx serve dist
```

## Deploy to Vercel

`vercel.json` serves the compiled WebAssembly bundle directly from `dist/`:

```bash
vercel --prod
```

## License

MIT

---

<strong>A Sabtain Ali production</strong>
