#version 100

attribute vec3 vertexPosition;
attribute vec2 vertexTexCoord;
attribute vec4 vertexColor;

uniform mat4 mvp;
uniform mat4 matModel;

varying vec2 fragTexCoord;
varying vec4 fragColor;
varying vec3 fragWorldPos;

void main() {
    fragTexCoord = vertexTexCoord;
