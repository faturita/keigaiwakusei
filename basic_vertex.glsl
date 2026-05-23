#version 330 core

layout(location = 0) in vec3 vertexPosition_modelspace;
layout(location = 1) in vec2 vertexUV;
layout(location = 2) in float vertexBrightness;

out vec2 UV;
out float brightness;

uniform mat4 MVP;

void main(void)
{
    //gl_Position.xyz = vertexPosition_modelspace;
    //gl_Position.w = 1.0;
    gl_Position = MVP * vec4(vertexPosition_modelspace,1);
    UV = vertexUV;
    brightness = vertexBrightness;
}
