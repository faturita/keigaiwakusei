/* ============================================================================
**
** Main Program - Keigawakusei - 24/05/2026
**
** Copyright (C) 2026  Rodrigo Ramele
**
** For personal, educationnal, and research purpose only, this software is
** provided under the Gnu GPL (V.3) license. To use this software in
** commercial application, please contact the author.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License V.3 for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
**
** ========================================================================= */

// http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-17-quaternions/

#include <stdio.h>
#include <stdlib.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <stdio.h>
#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <sstream>
using namespace std;

#include <stdlib.h>
#include <string.h>
#include <cmath>

// Include GLM
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
using namespace glm;

#include "shaderutils.h"
#include "openglutils.h"
#include "units/BoxVehicle.h"
#include "units/SmokeVehicle.h"
#include "commandline.h"

glm::mat4 sProjection;
glm::mat4 sView;
glm::vec3 sLightDir;
float sLightEnabled;


// vertices: interleaved pos(3)+uv(2) per vertex, 5 floats each; UVs generated from xz position
struct Mesh3DS { std::vector<float> vertices; int vertex_count; };

Mesh3DS load3DS(const char* filename) {
    Mesh3DS mesh = {{}, 0};
    FILE* f = fopen(filename, "rb");
    if (!f) { printf("Cannot open %s\n", filename); return mesh; }
    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    std::vector<float> raw_verts;
    std::vector<unsigned short> raw_indices;
    unsigned short chunk_id; unsigned int chunk_len;

    while (ftell(f) < file_size) {
        fread(&chunk_id, 2, 1, f);
        fread(&chunk_len, 4, 1, f);
        switch (chunk_id) {
            case 0x4d4d: case 0x3d3d: case 0x4100: break;
            case 0x4000: { char c; do { fread(&c, 1, 1, f); } while (c != '\0'); break; }
            case 0x4110: {
                unsigned short qty; fread(&qty, 2, 1, f);
                raw_verts.resize(qty * 3);
                fread(raw_verts.data(), sizeof(float), qty * 3, f);
                break;
            }
            case 0x4120: {
                unsigned short qty; fread(&qty, 2, 1, f);
                for (int i = 0; i < qty; i++) {
                    unsigned short a, b, c, flags;
                    fread(&a, 2, 1, f); fread(&b, 2, 1, f);
                    fread(&c, 2, 1, f); fread(&flags, 2, 1, f);
                    raw_indices.push_back(a);
                    raw_indices.push_back(b);
                    raw_indices.push_back(c);
                }
                break;
            }
            default: fseek(f, chunk_len - 6, SEEK_CUR); break;
        }
    }
    fclose(f);

    // Fixed UVs per vertex slot; brightness and normal computed per triangle
    static const float triUVs[3][2] = { {0.0f,0.0f}, {1.0f,0.0f}, {0.0f,1.0f} };
    static const float triBrightness[3] = { 0.3f, 0.5f, 0.2f };
    for (int i = 0; i < (int)raw_indices.size(); i += 3) {
        int ia = raw_indices[i], ib = raw_indices[i+1], ic = raw_indices[i+2];
        glm::vec3 va(raw_verts[ia*3], raw_verts[ia*3+1], raw_verts[ia*3+2]);
        glm::vec3 vb(raw_verts[ib*3], raw_verts[ib*3+1], raw_verts[ib*3+2]);
        glm::vec3 vc(raw_verts[ic*3], raw_verts[ic*3+1], raw_verts[ic*3+2]);
        glm::vec3 n = glm::normalize(glm::cross(vb - va, vc - va));
        int tri = i / 3;
        for (int j = 0; j < 3; j++) {
            unsigned short idx = raw_indices[i + j];
            mesh.vertices.push_back(raw_verts[idx*3]);
            mesh.vertices.push_back(raw_verts[idx*3+1]);
            mesh.vertices.push_back(raw_verts[idx*3+2]);
            mesh.vertices.push_back(triUVs[j][0]);
            mesh.vertices.push_back(triUVs[j][1]);
            mesh.vertices.push_back(triBrightness[tri % 3]);
            mesh.vertices.push_back(n.x);
            mesh.vertices.push_back(n.y);
            mesh.vertices.push_back(n.z);
        }
    }
    mesh.vertex_count = (int)mesh.vertices.size() / 9;
    printf("Loaded %s: %d triangles\n", filename, mesh.vertex_count / 3);
    return mesh;
}

int update(GLFWwindow* window)
{

    GLuint VertexArrayID;
    glGenVertexArrays(1, &VertexArrayID);
    glBindVertexArray(VertexArrayID);

    // Create and compile our GLSL program from the shaders
    GLuint programID = LoadShaders( "shaders/basic_vertex.glsl", "shaders/basic_fragment.glsl" );


    GLuint floorTexture = loadBMP_custom("textures/reflection.bmp");
    GLuint grassTexture = loadBMP_custom("textures/grass.bmp");
    GLuint metalTexture = loadBMP_custom("textures/metal.bmp");
    GLuint venusTexture = loadBMP_custom("textures/venus.bmp");
    GLuint MatrixID = glGetUniformLocation(programID, "MVP");
    GLuint normalMatrixID  = glGetUniformLocation(programID, "normalMatrix");
    GLuint lightDirID      = glGetUniformLocation(programID, "lightDir");
    GLuint lightEnabledID  = glGetUniformLocation(programID, "lightEnabled");

    BoxVehicle::init(programID);
    SmokeVehicle::init();

    //SmokeVehicle smoke;
    //smoke.setPosition(glm::vec3(50.0f, 0.0f, 50.0f));

    std::vector<BoxVehicle> vehicles(1000);
    for (int i = 0; i < 1000; i++) {
        float x = (i % 10) * 20.0f;
        float z = (i / 10) * 20.0f;
        vehicles[i].setPosition(glm::vec3(x, 10.0f, z));
        vehicles[i].setTexture(metalTexture);
    }

    glm::vec3 sunDir;
    glm::vec3 sunPos;



    GLuint axisProgramID = LoadShaders( "shaders/axis_shader.glsl", "shaders/axis_fragment.glsl" );
    GLuint axisColorID = glGetUniformLocation(axisProgramID, "axisColor");
    GLuint axisMatrixID = glGetUniformLocation(axisProgramID, "MVP");

    Mesh3DS carrierMesh = load3DS("units/carrier.3ds");
    GLuint carrierVBO;
    glGenBuffers(1, &carrierVBO);
    glBindBuffer(GL_ARRAY_BUFFER, carrierVBO);
    glBufferData(GL_ARRAY_BUFFER, carrierMesh.vertices.size() * sizeof(float), carrierMesh.vertices.data(), GL_STATIC_DRAW);

    GLuint skyProgramID = LoadShaders( "shaders/sky_vertex.glsl", "shaders/sky_fragment.glsl" );
    GLuint skyTexture = loadBMP_custom("textures/saturn.bmp");
    GLuint skyUVOffsetID = glGetUniformLocation(skyProgramID, "uvOffset");
    GLuint skyTexID = glGetUniformLocation(skyProgramID, "skyTexture");

    // Full-screen quad in clip space [-1,1]
    static const GLfloat skyQuad[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f,
        -1.0f, -1.0f,
         1.0f,  1.0f,
        -1.0f,  1.0f,
    };
    GLuint skyVBO;
    glGenBuffers(1, &skyVBO);
    glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyQuad), skyQuad, GL_STATIC_DRAW);



    // Projection is computed dynamically inside the render loop (far plane tracks camera altitude)

    // Position (x,y,z)
    GLfloat axisVertices[] = {
        // X axis (red)
        0.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f,   // origin to +X

        // Y axis (green)
        0.0f, 0.0f, 0.0f,   0.0f, 1.0f, 0.0f,   // origin to +Y

        // Z axis (blue)
        0.0f, 0.0f, 0.0f,   0.0f, 0.0f, 1.0f    // origin to +Z
    };

    // An array of 3 vectors which represents 3 vertices
    static const GLfloat g_vertex_buffer_data[] = {
       3.0f,  0.0f, 3.0f,
      -3.0f,  0.0f, 3.0f,
       0.0f,  3.0f, 0.0f,
    };

    // This will identify our vertex buffer
    //GLuint vertexbuffer;
    // Generate 1 buffer, put the resulting identifier in vertexbuffer
    //glGenBuffers(1, &vertexbuffer);
    // The following commands will talk about our 'vertexbuffer' buffer
    //glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
    // Give our vertices to OpenGL.
    //glBufferData(GL_ARRAY_BUFFER, sizeof(g_vertex_buffer_data), g_vertex_buffer_data, GL_STATIC_DRAW);


    GLuint axisVBO;
    glGenBuffers(1, &axisVBO);
    glBindBuffer(GL_ARRAY_BUFFER, axisVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axisVertices), axisVertices, GL_STATIC_DRAW);

    static const int horizon = 450;

    static const GLfloat floorVertices[] = {
        // positions           // texture coords
        -horizon,  0.0f, -horizon,   0.0f, 0.0f,
        horizon,  0.0f, -horizon,   horizon, 0.0f,
        horizon,  0.0f,  horizon,   horizon, horizon,

        -horizon,  0.0f, -horizon,   0.0f, 0.0f,
        horizon,  0.0f,  horizon,   horizon, horizon,
        -horizon,  0.0f,  horizon,   0.0f, horizon
    };



    GLuint vertexbuffer;
    glGenBuffers(1, &vertexbuffer);
    glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(floorVertices), floorVertices, GL_STATIC_DRAW);

    // Ocean grid: 128x128 quads centered at origin; vertex shader shifts by cameraXZ each frame
    const int OCEAN_N = 128;
    const float OCEAN_CELL = 2.0f * (float)horizon / (float)OCEAN_N;
    std::vector<float> oceanGridVerts;
    oceanGridVerts.reserve(OCEAN_N * OCEAN_N * 6 * 3);
    for (int oz = 0; oz < OCEAN_N; oz++) {
        for (int ox = 0; ox < OCEAN_N; ox++) {
            float gx0 = (ox - OCEAN_N / 2) * OCEAN_CELL;
            float gx1 = gx0 + OCEAN_CELL;
            float gz0 = (oz - OCEAN_N / 2) * OCEAN_CELL;
            float gz1 = gz0 + OCEAN_CELL;
            oceanGridVerts.insert(oceanGridVerts.end(), {gx0,0.f,gz0, gx1,0.f,gz0, gx1,0.f,gz1});
            oceanGridVerts.insert(oceanGridVerts.end(), {gx0,0.f,gz0, gx1,0.f,gz1, gx0,0.f,gz1});
        }
    }
    const int oceanVertCount = OCEAN_N * OCEAN_N * 6;

    GLuint oceanVBO;
    glGenBuffers(1, &oceanVBO);
    glBindBuffer(GL_ARRAY_BUFFER, oceanVBO);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(oceanGridVerts.size() * sizeof(float)), oceanGridVerts.data(), GL_STATIC_DRAW);

    GLuint oceanProgramID    = LoadShaders("shaders/ocean_vertex.glsl", "shaders/ocean_fragment.glsl");
    GLuint oceanMVP_ID       = glGetUniformLocation(oceanProgramID, "MVP");
    GLuint oceanCameraXZ_ID  = glGetUniformLocation(oceanProgramID, "cameraXZ");
    GLuint oceanCameraPos_ID = glGetUniformLocation(oceanProgramID, "cameraPos");
    GLuint oceanSunDir_ID    = glGetUniformLocation(oceanProgramID, "sunDir");
    GLuint oceanTime_ID      = glGetUniformLocation(oceanProgramID, "currentTime");
    GLuint oceanTex_ID       = glGetUniformLocation(oceanProgramID, "reflectionTex");

    // 8 Gerstner waves: direction, amplitude, spatial frequency, phase
    // waveVector = direction * frequency  (encodes both direction and wavenumber)
    struct WaveDef { float dx, dz, amp, freq, phase; };
    static const WaveDef waveDefs[8] = {
        { 1.0f,  0.0f,  1.5f, 0.08f, 0.00f },
        { 0.7f,  0.7f,  1.0f, 0.12f, 1.20f },
        { 0.0f,  1.0f,  0.75f, 0.16f, 2.40f },
        {-0.7f,  0.7f,  0.5f, 0.20f, 0.80f },
        { 0.9f,  0.4f,  0.35f, 0.24f, 1.60f },
        {-0.4f,  0.9f,  0.25f, 0.27f, 0.40f },
        { 0.5f, -0.9f,  0.15f, 0.30f, 3.00f },
        {-0.9f, -0.4f,  0.10f, 0.33f, 2.00f },
    };
    float wv2f[16], amps[8], freqs[8], phs[8];
    for (int i = 0; i < 8; i++) {
        wv2f[i*2]   = waveDefs[i].dx * waveDefs[i].freq;
        wv2f[i*2+1] = waveDefs[i].dz * waveDefs[i].freq;
        amps[i]     = waveDefs[i].amp;
        freqs[i]    = waveDefs[i].freq;
        phs[i]      = waveDefs[i].phase;
    }
    glUseProgram(oceanProgramID);
    glUniform1i (glGetUniformLocation(oceanProgramID, "numWaves"),    8);
    glUniform2fv(glGetUniformLocation(oceanProgramID, "waveVectors"), 8, wv2f);
    glUniform1fv(glGetUniformLocation(oceanProgramID, "amplitudes"),  8, amps);
    glUniform1fv(glGetUniformLocation(oceanProgramID, "frequencies"), 8, freqs);
    glUniform1fv(glGetUniformLocation(oceanProgramID, "wavePhases"),  8, phs);

    // pos(3) + uv(2) + normal(3) = 8 floats per vertex; brightness set constant via glVertexAttrib1f
    static const GLfloat cubeVertices[] = {
        // Front (z=+5), normal=(0,0,1)
        -5.0f,-5.0f, 5.0f, 0.0f,0.0f, 0.0f,0.0f,1.0f,
         5.0f,-5.0f, 5.0f, 1.0f,0.0f, 0.0f,0.0f,1.0f,
         5.0f, 5.0f, 5.0f, 1.0f,1.0f, 0.0f,0.0f,1.0f,
        -5.0f,-5.0f, 5.0f, 0.0f,0.0f, 0.0f,0.0f,1.0f,
         5.0f, 5.0f, 5.0f, 1.0f,1.0f, 0.0f,0.0f,1.0f,
        -5.0f, 5.0f, 5.0f, 0.0f,1.0f, 0.0f,0.0f,1.0f,
        // Back (z=-5), normal=(0,0,-1)
        -5.0f,-5.0f,-5.0f, 1.0f,0.0f, 0.0f,0.0f,-1.0f,
         5.0f, 5.0f,-5.0f, 0.0f,1.0f, 0.0f,0.0f,-1.0f,
         5.0f,-5.0f,-5.0f, 0.0f,0.0f, 0.0f,0.0f,-1.0f,
        -5.0f,-5.0f,-5.0f, 1.0f,0.0f, 0.0f,0.0f,-1.0f,
        -5.0f, 5.0f,-5.0f, 1.0f,1.0f, 0.0f,0.0f,-1.0f,
         5.0f, 5.0f,-5.0f, 0.0f,1.0f, 0.0f,0.0f,-1.0f,
        // Left (x=-5), normal=(-1,0,0)
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f,-1.0f,0.0f,0.0f,
        -5.0f,-5.0f, 5.0f, 1.0f,0.0f,-1.0f,0.0f,0.0f,
        -5.0f, 5.0f, 5.0f, 1.0f,1.0f,-1.0f,0.0f,0.0f,
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f,-1.0f,0.0f,0.0f,
        -5.0f, 5.0f, 5.0f, 1.0f,1.0f,-1.0f,0.0f,0.0f,
        -5.0f, 5.0f,-5.0f, 0.0f,1.0f,-1.0f,0.0f,0.0f,
        // Right (x=+5), normal=(1,0,0)
         5.0f,-5.0f,-5.0f, 1.0f,0.0f, 1.0f,0.0f,0.0f,
         5.0f, 5.0f, 5.0f, 0.0f,1.0f, 1.0f,0.0f,0.0f,
         5.0f,-5.0f, 5.0f, 0.0f,0.0f, 1.0f,0.0f,0.0f,
         5.0f,-5.0f,-5.0f, 1.0f,0.0f, 1.0f,0.0f,0.0f,
         5.0f, 5.0f,-5.0f, 1.0f,1.0f, 1.0f,0.0f,0.0f,
         5.0f, 5.0f, 5.0f, 0.0f,1.0f, 1.0f,0.0f,0.0f,
        // Top (y=+5), normal=(0,1,0)
        -5.0f, 5.0f,-5.0f, 0.0f,1.0f, 0.0f,1.0f,0.0f,
        -5.0f, 5.0f, 5.0f, 0.0f,0.0f, 0.0f,1.0f,0.0f,
         5.0f, 5.0f, 5.0f, 1.0f,0.0f, 0.0f,1.0f,0.0f,
        -5.0f, 5.0f,-5.0f, 0.0f,1.0f, 0.0f,1.0f,0.0f,
         5.0f, 5.0f, 5.0f, 1.0f,0.0f, 0.0f,1.0f,0.0f,
         5.0f, 5.0f,-5.0f, 1.0f,1.0f, 0.0f,1.0f,0.0f,
        // Bottom (y=-5), normal=(0,-1,0)
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f, 0.0f,-1.0f,0.0f,
         5.0f,-5.0f, 5.0f, 1.0f,1.0f, 0.0f,-1.0f,0.0f,
        -5.0f,-5.0f, 5.0f, 0.0f,1.0f, 0.0f,-1.0f,0.0f,
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f, 0.0f,-1.0f,0.0f,
         5.0f,-5.0f,-5.0f, 1.0f,0.0f, 0.0f,-1.0f,0.0f,
         5.0f,-5.0f, 5.0f, 1.0f,1.0f, 0.0f,-1.0f,0.0f,
    };

    GLuint cubeVBO;
    glGenBuffers(1, &cubeVBO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

    // Wireframe mode — uncomment to see triangle topology of all geometry
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    // Or, for an ortho camera :
    //glm::mat4 Projection = glm::ortho(-10.0f,10.0f,-10.0f,10.0f,0.0f,100.0f); // In world coordinates

    glm::vec3 cameraPos = glm::vec3(0.0f, 5.0f, -60.0f);
    glm::vec3 cameraUp  = glm::vec3(0.0f, 1.0f, 0.0f);

    float angle = 0;
    float declAngle = 0.0f;

    unsigned long timer = 0;
    float fps = 0.0f;

    do{
        // Clear the screen. It's not mentioned before Tutorial 02, but it can cause flickering, so it's there nonetheless.
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Sun travels a full circle in 10000 ticks; above horizon (day) for first 5000
        timer++;
        fps = getTimedFPS(fps, timer);
        printf("\rFPS: %6.1f", fps);
        fflush(stdout);
        float sunAngle = (float)(timer % 10000) / 10000.0f * 2.0f * 3.14159265f;
        sunDir = glm::vec3(cosf(sunAngle), sinf(sunAngle), 0.0f);
        sunPos = sunDir * 50.0f;
        float objectLightEnabled = (sunDir.y > 0.0f) ? 1.0f : 0.0f;

        float cameraSpeed = 0.05f; // adjust as needed
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            cameraPos += glm::vec3(cameraSpeed, 0.0f, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            cameraPos -= glm::vec3(cameraSpeed, 0.0f, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            declAngle += 0.01f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            declAngle -= 0.01f;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            cameraPos += glm::vec3(0.0f, cameraSpeed, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            cameraPos -= glm::vec3(0.0f, cameraSpeed, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
            cameraPos -= glm::vec3(0.0f, 0.0f, cameraSpeed);
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
            cameraPos += glm::vec3(0.0f, 0.0f, cameraSpeed);


        if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS)
            angle += 0.01f;
        if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
            angle -= 0.01f;

        static bool prevX = false, prevY = false, prevZ = false, prevC = false;
        bool curX = (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS);
        bool curY = (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS);
        bool curZ = (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS);
        bool curC = (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS);
        //if (curX && !prevX) smoke.triggerSource();
        //if (curY && !prevY) smoke.triggerForceY();   // Y key → Y-axis force (upward)
        //if (curZ && !prevZ) smoke.triggerForceZ();   // Z key → Z-axis force
        //if (curC && !prevC) smoke.triggerForceX();   // C key → X-axis force
        prevX = curX; prevY = curY; prevZ = curZ; prevC = curC;

        glm::vec3 rotated = glm::vec3(sinf(angle) * cosf(declAngle), sinf(declAngle), cosf(angle) * cosf(declAngle));

        glm::mat4 View = glm::lookAt(
            cameraPos,    // Camera position
            cameraPos + rotated, // Look at this point (look from where you are towards that direction, which is similar)
            cameraUp      // Up vector
        );

        // Far plane tracks camera altitude so the horizon always matches the floor extent.
        // Mirrors wakuseibokan: gluPerspective(45, aspect, 3.0, camera.pos[2] + horizon)
        float farPlane = cameraPos.y + (float)horizon * 3.0f;
        glm::mat4 Projection = glm::perspective(glm::radians(45.0f), (float)4 / (float)3, 0.1f, farPlane);

        sProjection   = Projection;
        sView         = View;
        sLightDir     = sunDir;
        sLightEnabled = objectLightEnabled;

        // -------------------------------------- Draw sky --------------------------------------
        // sky UV: 0.5/tan(half_fov) derived from perspective — makes sky world-fixed at screen center
        static const float sky_h = 0.5f / (tanf(glm::radians(22.5f)) * (4.0f / 3.0f)); // 0.5/tan(HFOV/2)
        static const float sky_v = 0.5f / tanf(glm::radians(22.5f));                    // 0.5/tan(VFOV/2)
        float offset_h = -angle * sky_h;
        float offset_v = declAngle * sky_v;

        glUseProgram(skyProgramID);
        glUniform2f(skyUVOffsetID, offset_h, offset_v);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, skyTexture);
        glUniform1i(skyTexID, 0);

        glDepthFunc(GL_LEQUAL);
        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, skyVBO);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDisableVertexAttribArray(0);
        glDepthFunc(GL_LESS);

        // -------------------------------------- Draw ocean (Gerstner waves) --------------------------------------
        glm::mat4 Model = glm::mat4(1.0f);
        glm::mat4 mvp   = Projection * View * Model;
        glm::mat3 identityNM(1.0f);

        glUseProgram(oceanProgramID);
        glm::mat4 oceanMVP = Projection * View;
        glUniformMatrix4fv(oceanMVP_ID,  1, GL_FALSE, &oceanMVP[0][0]);
        glUniform2f(oceanCameraXZ_ID,  cameraPos.x, cameraPos.z);
        glUniform3fv(oceanCameraPos_ID, 1, &cameraPos[0]);
        glUniform3fv(oceanSunDir_ID,    1, &sunDir[0]);
        glUniform1f(oceanTime_ID, (float)timer * 0.05f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floorTexture);
        glUniform1i(oceanTex_ID, 0);
        glEnableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, oceanVBO);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glDrawArrays(GL_TRIANGLES, 0, oceanVertCount);
        glDisableVertexAttribArray(0);

        // -------------------------------------- Draw seabed --------------------------------------
        glUseProgram(programID);
        Model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -100.0f, 0.0f));
        mvp   = Projection * View * Model;
        glUniformMatrix4fv(MatrixID,      1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, &identityNM[0][0]);
        glUniform3fv(lightDirID,  1, &sunDir[0]);
        glUniform1f(lightEnabledID, objectLightEnabled);
        GLuint texID = glGetUniformLocation(programID, "myTextureSampler");
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grassTexture);
        glUniform1i(texID, 0);
        glVertexAttrib1f(2, 1.0f);
        glVertexAttrib3f(3, 0.0f, 1.0f, 0.0f);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);


        // -------------------------------------- Draw axis --------------------------------------
        glUseProgram(axisProgramID);
        Model = glm::translate(glm::mat4(1.0f), glm::vec3(2.0f, 0.0f, 0.0f));
        mvp = Projection * View * Model; // Remember, matrix multiplication is the other way around
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(axisMatrixID, 1, GL_FALSE, &mvp[0][0]);
        glBindBuffer(GL_ARRAY_BUFFER, axisVBO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);

        // X axis
        glUniform3f(axisColorID, 1.0f, 0.0f, 0.0f);
        glDrawArrays(GL_LINES, 0, 2);

        // Y axis
        glUniform3f(axisColorID, 0.0f, 1.0f, 0.0f);
        glDrawArrays(GL_LINES, 2, 2);

        // Z axis
        glUniform3f(axisColorID, 0.0f, 0.0f, 1.0f);
        glDrawArrays(GL_LINES, 4, 2);

        glDisableVertexAttribArray(0);

        // -------------------------------------- Draw carrier.3ds --------------------------------------
        glUseProgram(programID);
        glm::mat4 carrierModel = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1,0,0));
        mvp = Projection * View * carrierModel;
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &mvp[0][0]);
        glm::mat3 carrierNM = glm::mat3(carrierModel);
        glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, &carrierNM[0][0]);
        glUniform3fv(lightDirID, 1, &sunDir[0]);
        glUniform1f(lightEnabledID, objectLightEnabled);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, metalTexture);
        glUniform1i(glGetUniformLocation(programID, "myTextureSampler"), 0);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3);
        glBindBuffer(GL_ARRAY_BUFFER, carrierVBO);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(3*sizeof(float)));
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(5*sizeof(float)));
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), (void*)(6*sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, carrierMesh.vertex_count);
        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(2);
        glDisableVertexAttribArray(3);

        // -------------------------------------- Draw cube at (0,10,0) — lighting enabled --------------------------------------
        for (auto& v : vehicles) v.draw();

        // -------------------------------------- Smoke at (50,0,50) --------------------------------------
        //smoke.update();
        //smoke.draw();

        // -------------------------------------- Draw sun (no lighting — it is the light source) --------------------------------------
        // Strip translation from view so the sun behaves as a sky object (always same direction, never moves with camera)
        glUseProgram(programID);
        glm::mat4 sunView = glm::mat4(glm::mat3(View));
        glm::mat4 sunModel = glm::translate(glm::mat4(1.0f), sunDir * 90.0f) * glm::scale(glm::mat4(1.0f), glm::vec3(0.2f));
        mvp = Projection * sunView * sunModel;
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, &identityNM[0][0]);
        glUniform1f(lightEnabledID, 0.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, venusTexture);
        glUniform1i(glGetUniformLocation(programID, "myTextureSampler"), 0);
        glVertexAttrib1f(2, 1.0f);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3*sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);

        // Swap buffers
        glfwSwapBuffers(window);
        glfwPollEvents();

    } // Check if the ESC key was pressed or the window was closed
    while( glfwGetKey(window, GLFW_KEY_ESCAPE ) != GLFW_PRESS &&
           glfwWindowShouldClose(window) == 0 );

    // Cleanup VBO and shader
    glDeleteBuffers(1, &vertexbuffer);
    glDeleteProgram(programID);
    glDeleteVertexArrays(1, &VertexArrayID);

    // Close OpenGL window and terminate GLFW
    glfwTerminate();

    return 0;
}

int main(int argc, char* argv[])
{
    // Initialise GLFW
    glewExperimental = true; // Needed for core profile
    if( !glfwInit() )
    {
        fprintf( stderr, "Failed to initialize GLFW\n" );
        return -1;
    }

    glfwWindowHint(GLFW_SAMPLES, 4); // 4x antialiasing
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3); // We want OpenGL 3.3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // To make MacOS happy; should not be needed
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // We don't want the old OpenGL

    // Open a window and create its OpenGL context
    GLFWwindow* window;

    GLFWmonitor* primary = glfwGetPrimaryMonitor();

    // -d: small debug window (handy during development); default: fullscreen
    if (isPresentCommandLineParameter(argc, argv, "-d"))
        window = glfwCreateWindow(1200, 800, "Keigawakusei", NULL, NULL);
    else
        window = glfwCreateWindow(1024, 768, "Keigawakusei", primary, NULL);
    if( window == NULL ){
        fprintf( stderr, "Failed to open GLFW window.\n" );
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window); // Initialize GLEW
    glewExperimental=true; // Needed in core profile
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return -1;
    }

    // Ensure we can capture the escape key being pressed below
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
    glEnable(GL_DEPTH_TEST);


    update(window);
}

        // Draw nothing, see you in tutorial 2 !
        // 1st attribute buffer : vertices
        // glEnableVertexAttribArray(0);
        // glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
        // glVertexAttribPointer(
        //    0,                  // attribute 0. No particular reason for 0, but must match the layout in the shader.
        //    3,                  // size
        //    GL_FLOAT,           // type
        //    GL_FALSE,           // normalized?
        //    0,                  // stride
        //    (void*)0            // array buffer offset
        // );
        // // Draw the triangle !
        // glDrawArrays(GL_TRIANGLES, 0, 3); // Starting from vertex 0; 3 vertices total -> 1 triangle
        // glDisableVertexAttribArray(0);