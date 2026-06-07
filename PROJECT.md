# PROJECT.md — keigaiwakusei (formerly galacticgun)
This file is maintained by Claude. It contains project-specific technical context.

## Performance Objective

**I want to have a lot of units fighting together at the same time using OpenGL shaders.**

This is why the project is being ported from legacy OpenGL (glBegin/glEnd, wakuseibokan style)
to modern OpenGL 3.3 core with VBOs and shaders — static shared VBOs allow many instances
to draw with minimal CPU overhead.

## Stack

- OpenGL 3.3 core profile, GLFW, GLEW, GLM
- Compile: `make` (from repo root)
- Main entry point: `src/keigaiwakusei.cpp`

## Reference Project

- `../wakuseibokan/src/` — predecessor game, use as template source
- When unsure how to implement a rendering feature, check there first
- Key file: `../wakuseibokan/src/ThreeMaxLoader.cpp` — 3DS loading and drawing patterns

## 3DS Model Rules

- Load vertex positions and face indices only (chunks 0x4110 and 0x4120)
- Do NOT use any other data from the .3ds file (no UVs, no normals, no materials)
- Generate UVs programmatically: assign fixed per-slot UVs `(0,0) (1,0) (0,1)` per triangle vertex
- Generate brightness programmatically: cycle `0.3 / 0.5 / 0.2` per triangle index

## Brightness Triangle Pattern

Taken from wakuseibokan. Each triangle gets a different gray shade so the triangulated
structure of the model is visible when the brightness is multiplied against the texture.
This is a deliberate visual feature of the game, not a bug.

## Shader Vertex Attribute Layout (basic_vertex.glsl / basic_fragment.glsl)

| Location | Type  | Name       | Notes                                      |
|----------|-------|------------|--------------------------------------------|
| 0        | vec3  | position   | model-space XYZ                            |
| 1        | vec2  | UV         | texture coordinates                        |
| 2        | float | brightness | 1.0 = full texture; use `glVertexAttrib1f(2, 1.0f)` for objects without per-triangle shading |

Stride for floor/cube VBOs: 5 floats (no brightness in buffer).
Stride for 3DS model VBOs: 6 floats (brightness packed after UV).

## Textures

- `textures/sea.bmp` — floor/ocean
- `textures/saturn.bmp` — sky background
- `textures/metal.bmp` — 3DS models and cube

## Current State (2026-06-04)

### Ocean floor — DONE (Gerstner waves)
The flat floor quad has been replaced with a Gerstner wave ocean:
- **Grid**: 128×128 quads (98304 triangles), centered on camera via `cameraXZ` uniform each frame.
  Each cell ≈ 7 units wide; covers full horizon (450 units).
- **Shaders**: `shaders/ocean_vertex.glsl` + `shaders/ocean_fragment.glsl`
- **8 Gerstner waves**: dominant swell (amp=3, wavelength≈78u) down to small cross-chop.
  Wave vectors defined as `direction * frequency`. `wavePhases` uploaded once at startup.
- **LOD**: displacement fades smoothstep(200, 380) so far ocean is flat — no wasted GPU.
- **Normals**: analytical (from Gerstner derivative), not finite differences.
- **Fragment**: Fresnel + Blinn-Phong specular + `reflection.bmp` sampled with normal-perturbed UV.
- **Time**: `(float)timer * 0.05f` — wave speed ≈ 3 world-units/sec, swell period ≈ 26 sec.

### Seabed — DONE
- Drawn at Y = -100, uses `textures/grass.bmp`.
- Purpose: islands will rise from this in the future.
- Uses the old 2-triangle flat quad + `basic_vertex/fragment.glsl` (programID).
- Seabed draw block is now self-contained (calls `glUseProgram(programID)` explicitly).

### Textures in use
- `textures/reflection.bmp` — ocean surface (replaced sea.bmp)
- `textures/grass.bmp`      — seabed
- `textures/saturn.bmp`     — sky
- `textures/metal.bmp`      — 3DS models and vehicles
- `textures/venus.bmp`      — sun billboard

### Next steps (planned)
- Tessendorf FFT-based waves (upgrade from Gerstner) — reference in `../tessendorf-ocean-waves/`
- Islands: raise seabed geometry toward water surface to create land masses
- Many units fighting simultaneously (original performance objective)

## Future: Tessendorf Ocean Waves (full FFT)

**Goal:** Replace the flat sea floor with a real-time Tessendorf ocean simulation.

This was attempted in wakuseibokan but was impossible there — legacy OpenGL (glBegin/glEnd)
has no path to GPU compute. Modern OpenGL 3.3 + compute shaders makes it viable.

### What it is
Tessendorf (SIGGRAPH 2001, "Simulating Ocean Water") models ocean surfaces in the frequency
domain using the Phillips spectrum (wind speed/direction → wave energy distribution), then
uses an Inverse FFT each frame to produce a spatial heightfield. The FFT is O(n² log n),
fast enough for real-time.

### What it produces
- Per-vertex height displacement (swells, chop)
- Per-vertex horizontal displacement (the characteristic choppy peaked crests)
- Surface normals (for correct lighting on the animated surface)

### Implementation path (when ready)
1. Generate Phillips spectrum on CPU once at startup → upload as a complex texture
2. Each frame: multiply by time-dependent phase factor in a compute shader
3. Run 2D IFFT on GPU (compute shader) → outputs height + displacement map
4. Bind displacement map in the floor vertex shader; displace Y and XZ per vertex
5. Recompute normals from the displacement gradient (also in vertex or compute shader)

### Dependencies needed
- OpenGL compute shaders (requires GL 4.3) — **means bumping context from 3.3 to 4.3**
- Or: CPU-side FFT with FFTW, upload result as texture each frame (simpler, lower perf)
- A subdivided floor mesh (current flat quad has only 6 vertices — needs NxN grid)

## Camera Controls

- A/D — strafe X
- Q/E — move Y
- R/F — move forward/backward (global Z)
- V/B — rotate (yaw)
- W/S — rotate (pitch / declination, camera X axis)

## Sky UV Calibration

To make the sky appear world-fixed, the UV offset per radian of camera rotation must be:

    offset_h = -angle    * 0.5 / tan(HFOV/2)    where tan(HFOV/2) = tan(VFOV/2) * aspect
    offset_v =  declAngle * 0.5 / tan(VFOV/2)

Derived from perspective: a point at infinity at screen center moves to NDC = -Δ/tan(half_FOV)
after rotating by Δ; the UV formula UV = pos*0.5 + offset requires Δoffset = 0.5*Δ/tan(half_FOV).

With VFOV=45°, aspect=4/3: sky_h ≈ 0.905, sky_v ≈ 1.207, ratio = 4/3 (the aspect ratio).
The sign difference (- for yaw, + for pitch) is empirical per texture orientation.
