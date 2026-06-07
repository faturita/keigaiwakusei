#version 330 core

in vec3 worldPos;
in vec3 vNormal;

uniform vec3      cameraPos;
uniform vec3      sunDir;
uniform sampler2D reflectionTex;

out vec4 fragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 V = normalize(cameraPos - worldPos);
    vec3 L = normalize(sunDir);

    // Fresnel — grazing angles reflect more sky
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 4.0);

    // Blinn-Phong specular highlight from sun
    vec3  H    = normalize(L + V);
    float spec = pow(max(dot(N, H), 0.0), 128.0);

    // Water color: deep blue in normal view, lighter at grazing angles
    vec3 deepColor    = vec3(0.01, 0.07, 0.20);
    vec3 shallowColor = vec3(0.07, 0.22, 0.42);
    vec3 waterColor   = mix(deepColor, shallowColor, fresnel * 0.65);

    // Sample reflection.bmp as fake sky reflection; perturb UV with surface normal
    vec2 reflUV    = worldPos.xz * 0.0008 + N.xz * 0.12;
    vec3 reflColor = texture(reflectionTex, reflUV).rgb;

    // Blend water base with reflection
    vec3 color = mix(waterColor, reflColor, fresnel * 0.50);

    // Sun specular (warm white)
    color += vec3(1.0, 0.96, 0.88) * spec * 0.85;

    // Dim at night — sunDir.y < 0 means below horizon
    float daylight = clamp(sunDir.y * 3.0 + 0.4, 0.15, 1.0);
    color *= daylight;

    fragColor = vec4(color, 1.0);
}
