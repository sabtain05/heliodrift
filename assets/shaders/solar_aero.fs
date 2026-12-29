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

void main() {
    vec4 base = texture2D(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec3 n = length(fragNormal) > 0.001 ? normalize(fragNormal) : vec3(0.0, 1.0, 0.0);
    vec3 l = normalize(uSunDir);
    vec3 v = normalize(uCameraPos - fragPosition);
    vec3 h = normalize(l + v);

    float ndl = max(dot(n, l), 0.0);
    float hemi = n.y * 0.5 + 0.5;
    vec3 skyFill = mix(uAmbientColor * 0.52, uAmbientColor * 1.15, hemi);

    float spec = pow(max(dot(n, h), 0.0), 28.0) * 0.24 * uSunIntensity;
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.2) * 0.28 * uSunIntensity;
    vec3 lit = base.rgb * (skyFill + uSunColor * ndl * (0.95 * uSunIntensity)) + uSunColor * (spec + rim);

    float dist = length(uCameraPos - fragPosition);
    float fogSpan = max(uFogEnd - uFogStart, 1.0);
    float distFog = clamp((dist - uFogStart) / fogSpan, 0.0, 1.0);
    float valleyMist = clamp((-fragPosition.y - 8.0) / 38.0, 0.0, 1.0) * 0.34;
    float fogFactor = clamp(distFog * distFog + valleyMist * distFog, 0.0, 1.0);

    vec3 finalCol = mix(lit, uFogColor, fogFactor);
    gl_FragColor = vec4(finalCol, base.a);
}
