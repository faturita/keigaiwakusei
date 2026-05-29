#version 330 core

in float vDensity;
out vec4 color;

void main() {
    vec2 pc = gl_PointCoord - vec2(0.5);
    float r = dot(pc, pc) * 4.0;
    if (r > 1.0) discard;
    float alpha = (1.0 - r) * clamp(vDensity * 0.4, 0.0, 0.75);
    color = vec4(0.85, 0.85, 0.85, alpha);
}
