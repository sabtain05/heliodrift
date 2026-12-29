#version 100
precision mediump float;

varying vec3 vDir;

uniform vec3 uSkyZenith;
uniform vec3 uSkyMid;
uniform vec3 uSkyHorizon;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSunGlow;
uniform float uSunIntensity;
uniform float uMoonIntensity;

void main() {
    vec3 dir = normalize(vDir);
    float elev = clamp(dir.y, -0.25, 1.0);

    float hMix = smoothstep(-0.08, 0.24, elev);
    float zMix = smoothstep(0.18, 0.78, elev);
    vec3 sky = mix(uSkyHorizon, uSkyMid, hMix);
    sky = mix(sky, uSkyZenith, zMix);

    vec3 sunD = normalize(uSunDir);
    float sunDot = max(dot(dir, sunD), 0.0);
