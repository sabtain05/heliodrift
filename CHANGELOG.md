# Changelog

All notable changes to HELIODRIFT are documented in this file.

## [3.2.0] - 2027-01-01

### Added
- **Relentless Heat-Seeking SAM Pursuit (`src/game.c`, `src/types.h`):** Incoming SAM rockets now lock directly onto the JF-17's engine exhaust/afterburner heat signature (with heightened turn authority during Boost) and persistently pursue the aircraft until decoyed by burning magnesium flares or destroyed mid-air by an anti-missile interceptor.
- **JF-17 Active Anti-Missile Defense System (`src/game.c`, `src/renderer.c`):** Mounted twin underwing anti-missile pods on the JF-17 Thunder and added launchable cyan-plume Anti-Missile Interceptors (`X` key / mobile `INTERCEPT` button) that home onto incoming SAMs and detonate them mid-air.
- **Interceptor Launch & Mid-Air Detonation SFX (`src/audio_gen.h`, `src/audio_gen.c`):** Added 44.1 kHz synthesized missile launch whoosh and mid-air interception shockwave boom audio.

### Changed
- **Intuitive Control & HUD Labels (`web/shell.html`, `web/styles.css`, `src/storage.c`):** Replaced `A/B` with **`BOOST`**, `BRK` with **`BRAKE`**, `FLR` with **`FLARE`**, added **`INTERCEPT`** mobile button and `ANTI-MISSILE READY [X]` HUD status, and updated lock/crash alerts to `HEAT-SEEKER LOCK` and `HEAT-SEEKER IMPACT`.

## [3.1.0] - 2026-12-31

### Added
- **Real Himalayan Terrain Collision (CFIT) & GPWS Warnings (`src/game.c`, `web/shell.html`):** Replaced artificial altitude clamping with true mountain/canyon terrain collision detection, live `TERRAIN • PULL UP` HUD cautions, and cockpit GPWS proximity warning tones.
- **Ridge-Launched SAM Missiles & Countermeasure Flares (`src/game.c`, `src/renderer.c`):** Added 3D homing Surface-to-Air Missiles with glowing rocket exhaust and smoke trails, `MISSILE LOCK • DEPLOY FLARES` RWR alerts, and deployable incandescent IR countermeasure flares (`F` key / mobile `FLR` button) to break radar lock.
- **Wingtip Condensation Vortices & JF-17 Airframe Polish (`src/game.c`, `src/renderer.c`):** Added high-G wingtip condensation trails, twin ventral stability strakes, and refined compact aviation navigation strobes.
- **Authentic Crash Diagnostics (`src/types.h`, `src/storage.c`, `web/shell.html`):** Displays tactical crash causes (`TERRAIN IMPACT (CFIT)` or `SAM INTERCEPTED`) on sortie loss.

### Changed
- **44.1 kHz Multi-Band Fighter Jet & Cockpit Audio (`src/audio_gen.h`, `src/audio_gen.c`):** Upgraded audio synthesis to 44.1 kHz with separate RD-93 style turbofan exhaust, high-pressure N2 compressor whine, deep sub-bass afterburner roar, canopy slipstream wind, pulsed RWR missile lock warnings, GPWS terrain beeps, flare ejection pops, and impact boom SFX.

### Removed
- Completely removed all geometric cone spires (`OBS_SPIRE`) and floating radar balloon spheres (`OBS_RADAR_BALLOON`) from gameplay and rendering.

## [3.0.0] - 2026-12-29

### Added
- **Streaming 3D Himalayan Terrain (`src/terrain.h`, `src/terrain.c`):** Replaced static cone peaks with a procedural 3D Himalayan mountain range using 4-octave ridged multifractal FBM, domain warping, snow-covered peaks, glacial basins, and a winding valley river with seamless chunk recycling.
- **Real-Time Dynamic Time-of-Day System (`src/time_of_day.h`, `src/time_of_day.c`):** Synchronized sky, sun/moon arc, fog, cloud shading, mountain lighting, starfield, and aircraft navigation lights to the player's actual local clock (`Asia/Karachi` / UTC+05:00 aware via JS-to-C bridge) with smooth transitions across Morning (05:00-10:59), Noon (11:00-15:59), Evening (16:00-18:59), and Night (19:00-04:59).
- **Procedural 3D Atmospheric Sky Dome (`assets/shaders/sky_dome.vs`, `assets/shaders/sky_dome.fs`):** Added a 3D Rayleigh/Mie-inspired sky dome with dynamic zenith-to-horizon gradients, directional sun/moon disc and corona glow, and a twinkling 3D night starfield.
- **Dynamic 3D Volumetric Clouds (`src/clouds.h`, `src/clouds.c`, `assets/shaders/cloud.vs`, `assets/shaders/cloud.fs`):** Implemented 3 altitude layers of multi-puff billowy clouds with procedural radial-noise textures, directional sun/moon scattering, back-to-front depth sorting, proximity fade, and fly-through atmospheric mist immersion.
- **Live Time-of-Day HUD & Mobile Throttle Controls (`web/shell.html`, `web/styles.css`):** Added a top-left live local clock and phase badge (`MORNING`, `NOON`, `EVENING`, `NIGHT`) plus touch-device `A/B` afterburner and `BRK` airbrake buttons.
- **Linux/CI Emscripten Build Script (`build.sh`):** Added a bash build script for reproducible WebAssembly compilation alongside `build.ps1`.

### Changed
- **JF-17 Thunder Visual Detail (`src/renderer.c`):** Refined PAF gunmetal-grey livery contrast, added a nose pitot probe, centerline drop tank, PAF tail crest accent, and dusk/night navigation lights (red port wingtip, green starboard wingtip, and white tail strobe).
- **Atmospheric Terrain & Lighting Shader (`assets/shaders/solar_aero.fs`):** Added procedural world-space Himalayan granite strata and alpine snow grain detail, hemisphere sky fill, dynamic sun/moon lighting, and valley-depth fog.
- **Multi-Layered Synthesized Jet Audio (`src/audio_gen.h`, `src/audio_gen.c`):** Upgraded procedural fighter jet audio with separate turbofan, afterburner roar, high-altitude wind, and acceleration/deceleration transition channels.
- **Flight & Camera Integration (`src/game.c`):** Added terrain-clearance safety clamping, continuous world-offset scrolling, smoother chase camera banking roll, and live time-of-day updates every frame without reloading.
- **WebAssembly Asset Bundle (`dist/`):** Preloaded only GLSL shaders into `dist/index.data` (7.3 KB) for faster Vercel loading and added Emscripten `< 3.1.51` GLFW callback compatibility in `src/storage.c`.

### Removed
- Removed all static 2D background sky image rendering (`DrawTextureCover`, `bg_*.png` runtime loading) and the manual `B`-key sky backdrop switcher.
- Removed static cone mountain peak arrays (`MountainPeak`) in favor of continuous 3D Himalayan terrain chunks.

## [2.0.0] - 2026-12-22

### Added
- **JF-17 Thunder Aircraft:** Replaced the placeholder geometry with a multi-part procedural 3D JF-17 Thunder (stepped delta wings, DSI side intakes, dorsal spine, radome nose, bubble canopy, wingtip missile rails, and pulsing afterburner plume), with optional `assets/models/jf17.glb` loading support.
- **Open-World Himalayan Environment:** Added endless snow-capped Himalayan mountain ranges, volumetric-style atmospheric clouds, and three switchable high-altitude sky backdrops (`B` key: golden sunset, Himalayan peaks, and sunlit clouds).
- **Aviation Speedometer HUD:** Added a bottom-right military-style digital HUD displaying real-time airspeed in `KM/H`, altitude in meters, and an afterburner (`A/B`) indicator.
- **Jet Engine & Wind Audio:** Implemented continuous procedural jet turbine and wind audio with speed-based pitch and volume modulation, smooth fade-out on crash, browser audio-unlock handling, and optional `.ogg` file support.
- **Cinematic Chase Camera:** Added a smooth third-person chase camera with banking roll, pitch lead, dynamic speed-based FOV, and crash camera shake.
- **Start Screen & Controls:** Added the JF-17 Thunder banner card (`jf17_card.jpg`), pause/resume support (`P` / `Esc`), afterburner (`Shift`) and airbrake (`Ctrl`) controls, and mobile touch steering.

### Changed
- **Open-World Flight Physics:** Transitioned from tunnel-constrained movement to free 3D open-world endless flight with smooth banking, pitching, and natural aviation obstacles (mountain spires and tethered radar beacons).
- **Atmospheric Shader (`solar_aero.fs`):** Updated forward lighting for golden sunset tinting, rim highlights, and distance-based horizon fog.
- **WebAssembly & Asset Pipeline:** Converted sky backdrop textures to `.png` for Raylib WebGL compatibility, guarded JS/WASM bridges with `__EMSCRIPTEN__`, and added HiDPI canvas scaling (`devicePixelRatio` capped at 2x).

### Removed
- Removed the circular tunnel geometry, walls, and tunnel-based camera/movement systems.
- Removed the blue block placeholder aircraft.
- Completely removed the score counter, multipliers, and all score-related UI and calculations.

## [1.0.0] - 2026-12-05

### Added
- Procedural 3D 360-degree rotating sky-highway and hover-craft built in C and raylib.
- Solar Aero daylight theme with custom GLSL directional lighting, rim lighting, atmospheric sky fog, and lightweight bloom post-processing.
- Near-miss detection system with 2x to 8x score multiplier stacking, sunburst-gold screen flash, micro-screen-shake, and pitch-scaled procedural audio.
- 0.2-second instant restart loop with 3D geometric crash shard shattering.
- Persistent Ghost Racer and high score saving via browser localStorage.
- Frosted-glass HTML HUD using Outfit, Inter, and Roboto Mono fonts with desktop keyboard and mobile touch controls.
- Emscripten WebAssembly PowerShell build pipeline and Vercel static deployment configuration.
