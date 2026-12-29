#version 100
precision mediump float;

varying vec2 fragTexCoord;
varying vec4 fragColor;
varying vec3 fragWorldPos;

uniform sampler2D texture0;
uniform vec3 uCameraPos;
uniform vec3 uSunDir;
uniform vec3 uCloudLit;
uniform vec3 uCloudShadow;
uniform vec3 uSunGlow;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

void main() {
    vec4 tex = texture2D(texture0, fragTexCoord);
    float density = tex.a * fragColor.a;
    if (density < 0.015) discard;

    vec3 viewDir = normalize(fragWorldPos - uCameraPos);
    vec3 sunD = normalize(uSunDir);
    float forwardScatter = pow(max(dot(viewDir, sunD), 0.0), 4.0);

    float verticalLight = clamp((1.0 - fragTexCoord.y) * 0.72 + tex.r * 0.38, 0.0, 1.0);
    vec3 baseCol = mix(uCloudShadow, uCloudLit, verticalLight);
    baseCol += uSunGlow * (forwardScatter * (0.28 + (1.0 - density) * 0.45));

    float dist = length(fragWorldPos - uCameraPos);
    float nearFade = smoothstep(3.5, 16.0, dist);
    float fogSpan = max(uFogEnd - uFogStart, 1.0);
    float fogT = clamp((dist - uFogStart) / fogSpan, 0.0, 1.0);
    vec3 finalCol = mix(baseCol, uFogColor, fogT * fogT * 0.85);

    gl_FragColor = vec4(finalCol, density * nearFade);
}
