#include "BoxVehicle.h"
#include <glm/gtc/matrix_transform.hpp>

GLuint BoxVehicle::vbo = 0;
GLuint BoxVehicle::program = 0;
GLuint BoxVehicle::matrixID = 0;
GLuint BoxVehicle::normalMatrixID = 0;
GLuint BoxVehicle::lightDirID = 0;
GLuint BoxVehicle::lightEnabledID = 0;
GLuint BoxVehicle::texSamplerID = 0;
glm::mat4 BoxVehicle::sProjection;
glm::mat4 BoxVehicle::sView;
glm::vec3 BoxVehicle::sLightDir;
float BoxVehicle::sLightEnabled = 0.0f;

// pos(3) + uv(2) + normal(3) = 8 floats per vertex
static const GLfloat cubeVerts[] = {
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

BoxVehicle::BoxVehicle()
    : name(""), number(0), height(1.0f), width(1.0f), length(1.0f),
      position(0.0f), textureID(0) {}

void BoxVehicle::setPosition(glm::vec3 pos) { position = pos; }
void BoxVehicle::setTexture(GLuint texID)   { textureID = texID; }
void BoxVehicle::setModel(const std::string& modelName) { name = modelName; }

void BoxVehicle::init(GLuint programID) {
    program        = programID;
    matrixID       = glGetUniformLocation(programID, "MVP");
    normalMatrixID = glGetUniformLocation(programID, "normalMatrix");
    lightDirID     = glGetUniformLocation(programID, "lightDir");
    lightEnabledID = glGetUniformLocation(programID, "lightEnabled");
    texSamplerID   = glGetUniformLocation(programID, "myTextureSampler");

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVerts), cubeVerts, GL_STATIC_DRAW);
}

void BoxVehicle::beginFrame(const glm::mat4& projection, const glm::mat4& view,
                            const glm::vec3& lightDir, float lightEnabled) {
    sProjection   = projection;
    sView         = view;
    sLightDir     = lightDir;
    sLightEnabled = lightEnabled;
}

void BoxVehicle::draw() {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position) *
                      glm::scale(glm::mat4(1.0f), glm::vec3(width / 10.0f, height / 10.0f, length / 10.0f));
    glm::mat4 mvp   = sProjection * sView * model;
    glm::mat3 nm    = glm::transpose(glm::inverse(glm::mat3(model)));

    glUseProgram(program);
    glUniformMatrix4fv(matrixID,       1, GL_FALSE, &mvp[0][0]);
    glUniformMatrix3fv(normalMatrixID, 1, GL_FALSE, &nm[0][0]);
    glUniform3fv(lightDirID,  1, &sLightDir[0]);
    glUniform1f(lightEnabledID, sLightEnabled);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(texSamplerID, 0);

    glVertexAttrib1f(2, 1.0f);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(3);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(3);
}
