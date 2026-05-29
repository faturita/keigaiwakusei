#version 330 core

layout(location = 0) in vec4 aPosDens; // xyz = world position, w = density

uniform mat4 MVP;

out float vDensity;

void main() {
    gl_Position  = MVP * vec4(aPosDens.xyz, 1.0);
    gl_PointSize = clamp(aPosDens.w * 8.0, 2.0, 32.0);
    vDensity     = aPosDens.w;
}
