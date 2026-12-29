#version 100
precision mediump float;

varying vec2 fragTexCoord;
varying vec4 fragColor;
varying vec3 fragPosition;
varying vec3 fragNormal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uAmbientColor;
uniform vec3 uCameraPos;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uSunIntensity;
uniform float uTime;

float hash31(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

float noise3d(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash31(i + vec3(0.0, 0.0, 0.0));
    float n100 = hash31(i + vec3(1.0, 0.0, 0.0));
    float n010 = hash31(i + vec3(0.0, 1.0, 0.0));
    float n110 = hash31(i + vec3(1.0, 1.0, 0.0));
    float n001 = hash31(i + vec3(0.0, 0.0, 1.0));
    float n101 = hash31(i + vec3(1.0, 0.0, 1.0));
    float n011 = hash31(i + vec3(0.0, 1.0, 1.0));
    float n111 = hash31(i + vec3(1.0, 1.0, 1.0));
    float nx00 = mix(n000, n100, f.x);
    float nx10 = mix(n010, n110, f.x);
    float nx01 = mix(n001, n101, f.x);
    float nx11 = mix(n011, n111, f.x);
    return mix(mix(nx00, nx10, f.y), mix(nx01, nx11, f.y), f.z);
}

void main() {
    vec4 base = texture2D(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 n = length(fragNormal) > 0.001 ? normalize(fragNormal) : vec3(0.0, 1.0, 0.0);
    vec3 l = normalize(uSunDir);
    vec3 v = normalize(uCameraPos - fragPosition);
    vec3 h = normalize(l + v);

    // Procedural Himalayan granite rock strata and alpine snow grain
    float strata = noise3d(fragPosition * vec3(0.08, 0.22, 0.08)) * 0.65
                 + noise3d(fragPosition * vec3(0.24, 0.45, 0.24)) * 0.35;
    float rockMask = clamp(1.0 - n.y * 1.15, 0.0, 1.0);
    vec3 detailTint = mix(vec3(0.92 + strata * 0.14), vec3(0.76 + strata * 0.42), rockMask);
    vec3 albedo = base.rgb * detailTint;

    float ndl = max(dot(n, l), 0.0);
    float hemi = n.y * 0.5 + 0.5;
    vec3 skyFill = mix(uAmbientColor * 0.48, uAmbientColor * 1.12, hemi);

    float spec = pow(max(dot(n, h), 0.0), 32.0) * 0.22 * uSunIntensity;
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.4) * 0.25 * uSunIntensity;
    vec3 lit = albedo * (skyFill + uSunColor * ndl * (0.94 * uSunIntensity)) + uSunColor * (spec + rim);

    float dist = length(uCameraPos - fragPosition);
    float fogSpan = max(uFogEnd - uFogStart, 1.0);
    float distFog = clamp((dist - uFogStart) / fogSpan, 0.0, 1.0);
    float valleyMist = clamp((-fragPosition.y - 8.0) / 38.0, 0.0, 1.0) * 0.32;
    float fogFactor = clamp(distFog * distFog + valleyMist * distFog, 0.0, 1.0);

    vec3 finalCol = mix(lit, uFogColor, fogFactor);
    gl_FragColor = vec4(finalCol, base.a);
}
