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
