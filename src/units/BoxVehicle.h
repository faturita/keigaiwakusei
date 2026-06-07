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

	void getViewPort(glm::vec3 &Up, glm::vec3 &position, glm::vec3 &forward);

    static void init(GLuint programID);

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

};

#endif // BOXVEHICLE_H
