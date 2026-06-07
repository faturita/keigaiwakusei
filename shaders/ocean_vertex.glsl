#version 330 core

layout(location = 0) in vec3 position;

// Up to 8 Gerstner waves passed as uniform arrays
uniform vec2  waveVectors[8];
uniform float amplitudes[8];
uniform float frequencies[8];
uniform float wavePhases[8];
uniform int   numWaves;
uniform float currentTime;

uniform mat4 MVP;
uniform vec2 cameraXZ;   // camera XZ offset — grid follows camera

out vec3 worldPos;
out vec3 vNormal;

void main() {
    // Shift grid to camera position so ocean extends to horizon in all directions
    vec2 wXZ = position.xz + cameraXZ;

    // LOD: suppress wave displacement beyond 60% of horizon to keep far water flat
    float dist  = length(position.xz);
    float lod   = 1.0 - smoothstep(200.0, 380.0, dist);

    float h    = 0.0;
    vec2  hD   = vec2(0.0);
    float dhdx = 0.0;
    float dhdz = 0.0;

    for (int i = 0; i < numWaves; i++) {
        float phi  = dot(waveVectors[i], wXZ) - frequencies[i] * currentTime + wavePhases[i];
        float cosP = cos(phi);
        float sinP = sin(phi);
        float wlen = length(waveVectors[i]);

        h    += amplitudes[i] * cosP;
        if (wlen > 0.0001)
            hD -= (waveVectors[i] / wlen) * amplitudes[i] * sinP;

        // Analytical partial derivatives for normals (cheaper than finite diff)
        dhdx -= waveVectors[i].x * amplitudes[i] * sinP;
        dhdz -= waveVectors[i].y * amplitudes[i] * sinP;
    }

    h    *= lod;
    hD   *= lod;
    dhdx *= lod;
    dhdz *= lod;

    vec3 pos = vec3(wXZ.x + hD.x, h, wXZ.y + hD.y);
    vNormal  = normalize(vec3(-dhdx, 1.0, -dhdz));
    worldPos = pos;

    gl_Position = MVP * vec4(pos, 1.0);
}
