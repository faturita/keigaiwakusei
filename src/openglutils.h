#ifndef OPENGLUTILS_H
#define OPENGLUTILS_H

#include <GL/glew.h>
#include <GLFW/glfw3.h>

GLuint loadBMP_custom(const char * imagepath);
float getTimedFPS(float fps, unsigned long timer);

#endif // OPENGLUTILS_H