#version 330 core

layout(location = 0) in vec3 vertexPosition_modelspace;
layout(location = 1) in vec2 vertexUV;
layout(location = 2) in float vertexBrightness;
layout(location = 3) in vec3 vertexNormal;

out vec2 UV;
out float brightness;
out vec3 fragNormal;

uniform mat4 MVP;
uniform mat3 normalMatrix;

void main(void)
{
    gl_Position = MVP * vec4(vertexPosition_modelspace,1);
    UV = vertexUV;
    brightness = vertexBrightness;
    fragNormal = normalize(normalMatrix * vertexNormal);
}
