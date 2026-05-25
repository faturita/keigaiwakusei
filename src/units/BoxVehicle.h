#ifndef BOXVEHICLE_H
#define BOXVEHICLE_H

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>

class BoxVehicle {
public:
    BoxVehicle();
    void setPosition(glm::vec3 pos);
    void setTexture(GLuint texID);
    void setModel(const std::string& modelName);
    void draw();

    static void init(GLuint programID);
    static void beginFrame(const glm::mat4& projection, const glm::mat4& view,
                           const glm::vec3& lightDir, float lightEnabled);

protected:
    std::string name;
    int number;
    float height, width, length;

private:
    glm::vec3 position;
    GLuint textureID;

    static GLuint vbo;
    static GLuint program;
    static GLuint matrixID;
    static GLuint normalMatrixID;
    static GLuint lightDirID;
    static GLuint lightEnabledID;
    static GLuint texSamplerID;

    static glm::mat4 sProjection;
    static glm::mat4 sView;
    static glm::vec3 sLightDir;
    static float sLightEnabled;
};

#endif // BOXVEHICLE_H
