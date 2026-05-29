#ifndef SMOKEVEHICLE_H
#define SMOKEVEHICLE_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "FluidSolver.h"

class SmokeVehicle {
public:
    SmokeVehicle();
    ~SmokeVehicle();

    void setPosition(glm::vec3 pos);
    void triggerSource();
    void triggerForceX();
    void triggerForceY();
    void triggerForceZ();
    void update();
    void draw();

    static void init();

private:
    glm::vec3 position;
    glm::vec3 flowDir;  // direction of continuous particle flow
    FluidSolver solver;
    bool addsource;
    int addforce[3]; // [0]=x-axis  [1]=y-axis  [2]=z-axis
    std::vector<float> verts; // 4 floats per point: x,y,z,density

    static GLuint program;
    static GLuint vbo;
    static GLuint matrixID;
};

#endif // SMOKEVEHICLE_H
