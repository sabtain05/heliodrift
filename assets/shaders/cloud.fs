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
