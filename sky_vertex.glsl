#version 330 core

layout(location = 0) in vec2 pos;

out vec2 UV;

uniform vec2 uvOffset;

void main() {
    // z=1, w=1 → NDC depth = 1.0 (max), always behind everything
    gl_Position = vec4(pos, 1.0, 1.0);
    UV = pos * 0.5 + uvOffset;
}
