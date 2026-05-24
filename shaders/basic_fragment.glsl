#version 330 core

in vec2 UV;
in float brightness;
in vec3 fragNormal;
out vec3 color;

uniform sampler2D myTextureSampler;
uniform vec3 lightDir;
uniform float lightEnabled;

void main(void)
{
    float ambient = 0.3;
    float diffuse = max(0.0, dot(normalize(fragNormal), lightDir));
    float lighting = mix(1.0, ambient + diffuse * (1.0 - ambient), lightEnabled);
    color = texture(myTextureSampler, UV).rgb * brightness * lighting;
}
