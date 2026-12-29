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

    float horizonBand = exp(-abs(elev) * 6.5);
    float mieGlow = pow(sunDot, 5.0) * 0.45 + pow(sunDot, 28.0) * 0.65;
    sky += uSunGlow * (mieGlow * (0.45 + 0.55 * horizonBand)) * max(uSunIntensity, uMoonIntensity * 0.55);

    float disc = smoothstep(0.9985, 0.9996, sunDot);
    float halo = pow(sunDot, 160.0) * 0.75;
    sky += uSunColor * (disc * 1.45 + halo) * max(uSunIntensity, uMoonIntensity);

    if (elev < 0.0) {
        sky = mix(uSkyHorizon, uSkyHorizon * 0.78, clamp(-elev * 4.0, 0.0, 1.0));
    }

    gl_FragColor = vec4(sky, 1.0);
}
