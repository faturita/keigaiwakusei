#version 330 core

in vec2 UV;
in float brightness;
out vec3 color;

uniform sampler2D myTextureSampler;

void main(void)
{
    color = texture(myTextureSampler, UV).rgb * brightness;
}
