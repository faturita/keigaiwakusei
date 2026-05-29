/*
 * SmokeVehicle — fluid-based smoke effect using the Stam solver.
 * Based on 3dfluid.c; renders as point sprites in OpenGL 3.3 core.
 */

#include "SmokeVehicle.h"
#include "../shaderutils.h"
#include <glm/gtc/matrix_transform.hpp>

GLuint SmokeVehicle::program   = 0;
GLuint SmokeVehicle::vbo       = 0;
GLuint SmokeVehicle::matrixID  = 0;

extern glm::mat4 sProjection;
extern glm::mat4 sView;

static const float CELL_SIZE  = 1.0f;
static const float DENS_THRESHOLD = 0.01f;

SmokeVehicle::SmokeVehicle() : position(0.0f), flowDir(1.0f, 0.0f, 0.0f), addsource(false) {
    addforce[0] = addforce[1] = addforce[2] = 0;
    verts.reserve(FluidSolver::SIZE * FluidSolver::SIZE * FluidSolver::SIZE * 4);
}

SmokeVehicle::~SmokeVehicle() {}

void SmokeVehicle::setPosition(glm::vec3 pos) { position = pos; }

void SmokeVehicle::init() {
    program  = LoadShaders("shaders/smoke_vertex.glsl", "shaders/smoke_fragment.glsl");
    matrixID = glGetUniformLocation(program, "MVP");

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    int maxPts = (FluidSolver::SIZE+2) * (FluidSolver::SIZE+2) * (FluidSolver::SIZE+2);
    glBufferData(GL_ARRAY_BUFFER, maxPts * 4 * sizeof(float), nullptr, GL_STREAM_DRAW);

    glEnable(GL_PROGRAM_POINT_SIZE);
}

void SmokeVehicle::triggerSource()  { addsource    = 1; }
void SmokeVehicle::triggerForceX()  { addforce[0]  = 1; }
void SmokeVehicle::triggerForceY()  { addforce[1]  = 1; }
void SmokeVehicle::triggerForceZ()  { addforce[2]  = 1; }

static const float FORCE  = 100.0f;  // velocity impulse — matches original force*10
static const float SOURCE = 500.0f;  // density per injection

void SmokeVehicle::update() {
    int M = FluidSolver::SIZE;
    int mid = M / 2;

    // Mirror get_force_source() from 3dfluid.c: each flag is one-shot,
    // forces applied near the corresponding face (edge cells), source at centre.
    if (addforce[0]) {
        solver.addVelocity(2,   mid, mid, FORCE, 0.0f,  0.0f);
        addforce[0] = 0;
    }
    if (addforce[1]) {
        solver.addVelocity(mid, 2,   mid, 0.0f,  FORCE, 0.0f);
        addforce[1] = 0;
    }
    if (addforce[2]) {
        solver.addVelocity(mid, mid, 2,   0.0f,  0.0f,  FORCE);
        addforce[2] = 0;
    }
    if (addsource) {
        solver.addDensity(mid, mid, mid, SOURCE);
        addsource = 0;
    }

    // Continuous flow: inject near the low-X face along flowDir.
    solver.addVelocity(2, mid, mid, flowDir.x * 5.0f, flowDir.y * 5.0f, flowDir.z * 5.0f);

    solver.step();
}

void SmokeVehicle::draw() {
    verts.clear();
    float half = FluidSolver::SIZE / 2.0f;
    for (int i = 1; i <= FluidSolver::SIZE; i++)
    for (int j = 1; j <= FluidSolver::SIZE; j++)
    for (int k = 1; k <= FluidSolver::SIZE; k++) {
        float d = solver.getDensity(i, j, k);
        if (d < DENS_THRESHOLD) continue;
        verts.push_back(position.x + (i - half) * CELL_SIZE);
        verts.push_back(position.y + j * CELL_SIZE);
        verts.push_back(position.z + (k - half) * CELL_SIZE);
        verts.push_back(d);
    }

    if (verts.empty()) return;

    glm::mat4 mvp = sProjection * sView;

    glUseProgram(program);
    glUniformMatrix4fv(matrixID, 1, GL_FALSE, &mvp[0][0]);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, verts.size() * sizeof(float), verts.data());

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glDrawArrays(GL_POINTS, 0, (GLsizei)(verts.size() / 4));
    glDisableVertexAttribArray(0);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
