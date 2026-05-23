#version 330 core

in vec2 UV;
out vec3 color;

uniform sampler2D skyTexture;

void main() {
    color = texture(skyTexture, UV).rgb;
}
