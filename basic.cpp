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

GLuint LoadShaders(const char * vertex_file_path,const char * fragment_file_path){

    // Create the shaders
    GLuint VertexShaderID = glCreateShader(GL_VERTEX_SHADER);
    GLuint FragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);

    // Read the Vertex Shader code from the file
    std::string VertexShaderCode;
    std::ifstream VertexShaderStream(vertex_file_path, std::ios::in);
    if(VertexShaderStream.is_open()){
        std::stringstream sstr;
        sstr << VertexShaderStream.rdbuf();
        VertexShaderCode = sstr.str();
        VertexShaderStream.close();
    }else{
        printf("Impossible to open %s. Are you in the right directory ? Don't forget to read the FAQ !\n", vertex_file_path);
        getchar();
        return 0;
    }

    // Read the Fragment Shader code from the file
    std::string FragmentShaderCode;
    std::ifstream FragmentShaderStream(fragment_file_path, std::ios::in);
    if(FragmentShaderStream.is_open()){
        std::stringstream sstr;
        sstr << FragmentShaderStream.rdbuf();
        FragmentShaderCode = sstr.str();
        FragmentShaderStream.close();
    }

    GLint Result = GL_FALSE;
    int InfoLogLength;

    // Compile Vertex Shader
    printf("Compiling shader : %s\n", vertex_file_path);
    char const * VertexSourcePointer = VertexShaderCode.c_str();
    glShaderSource(VertexShaderID, 1, &VertexSourcePointer , NULL);
    glCompileShader(VertexShaderID);

    // Check Vertex Shader
    glGetShaderiv(VertexShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(VertexShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> VertexShaderErrorMessage(InfoLogLength+1);
        glGetShaderInfoLog(VertexShaderID, InfoLogLength, NULL, &VertexShaderErrorMessage[0]);
        printf("%s\n", &VertexShaderErrorMessage[0]);
    }

    // Compile Fragment Shader
    printf("Compiling shader : %s\n", fragment_file_path);
    char const * FragmentSourcePointer = FragmentShaderCode.c_str();
    glShaderSource(FragmentShaderID, 1, &FragmentSourcePointer , NULL);
    glCompileShader(FragmentShaderID);

    // Check Fragment Shader
    glGetShaderiv(FragmentShaderID, GL_COMPILE_STATUS, &Result);
    glGetShaderiv(FragmentShaderID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> FragmentShaderErrorMessage(InfoLogLength+1);
        glGetShaderInfoLog(FragmentShaderID, InfoLogLength, NULL, &FragmentShaderErrorMessage[0]);
        printf("%s\n", &FragmentShaderErrorMessage[0]);
    }

    // Link the program
    printf("Linking program\n");
    GLuint ProgramID = glCreateProgram();
    glAttachShader(ProgramID, VertexShaderID);
    glAttachShader(ProgramID, FragmentShaderID);
    glLinkProgram(ProgramID);

    // Check the program
    glGetProgramiv(ProgramID, GL_LINK_STATUS, &Result);
    glGetProgramiv(ProgramID, GL_INFO_LOG_LENGTH, &InfoLogLength);
    if ( InfoLogLength > 0 ){
        std::vector<char> ProgramErrorMessage(InfoLogLength+1);
        glGetProgramInfoLog(ProgramID, InfoLogLength, NULL, &ProgramErrorMessage[0]);
        printf("%s\n", &ProgramErrorMessage[0]);
    }

    glDetachShader(ProgramID, VertexShaderID);
    glDetachShader(ProgramID, FragmentShaderID);

    glDeleteShader(VertexShaderID);
    glDeleteShader(FragmentShaderID);

    return ProgramID;
}

GLuint loadBMP_custom(const char * imagepath){
    printf("Reading image %s\n", imagepath);

    unsigned char header[54]; // BMP header is 54 bytes
    unsigned int dataPos;
    unsigned int width, height;
    unsigned int imageSize;
    unsigned char * data;

    FILE * file = fopen(imagepath,"rb");
    if (!file){printf("%s could not be opened.\n", imagepath); return 0;}

    if ( fread(header, 1, 54, file)!=54 ){
        printf("Not a correct BMP file\n");
        return 0;
    }
    if ( header[0]!='B' || header[1]!='M' ){
        printf("Not a correct BMP file\n");
        return 0;
    }
    dataPos    = *(int*)&(header[0x0A]);
    imageSize  = *(int*)&(header[0x22]);
    width      = *(int*)&(header[0x12]);
    height     = *(int*)&(header[0x16]);
    if (imageSize==0) imageSize=width*height*3;
    if (dataPos==0) dataPos=54;
    data = new unsigned char [imageSize];
    fread(data,1,imageSize,file);
    fclose(file);

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0,GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);  
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);  
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    delete [] data;

    return textureID;
}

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

    // Fixed UVs per vertex slot within each triangle; brightness cycles per triangle (matches wakuseibokan pattern)
    static const float triUVs[3][2] = { {0.0f,0.0f}, {1.0f,0.0f}, {0.0f,1.0f} };
    static const float triBrightness[3] = { 0.3f, 0.5f, 0.2f };
    for (int i = 0; i < (int)raw_indices.size(); i++) {
        unsigned short idx = raw_indices[i];
        int tri = i / 3;
        mesh.vertices.push_back(raw_verts[idx*3]);
        mesh.vertices.push_back(raw_verts[idx*3+1]);
        mesh.vertices.push_back(raw_verts[idx*3+2]);
        mesh.vertices.push_back(triUVs[i % 3][0]);
        mesh.vertices.push_back(triUVs[i % 3][1]);
        mesh.vertices.push_back(triBrightness[tri % 3]);
    }
    mesh.vertex_count = (int)mesh.vertices.size() / 6;
    printf("Loaded %s: %d triangles\n", filename, mesh.vertex_count / 3);
    return mesh;
}

int main()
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
    GLFWwindow* window; // (In the accompanying source code, this variable is global for simplicity)

    GLFWmonitor * primary = glfwGetPrimaryMonitor();
    const GLFWvidmode * mode = glfwGetVideoMode(primary);


    window = glfwCreateWindow( 1024, 768, "Tutorial 01", primary, NULL);
    if( window == NULL ){
        fprintf( stderr, "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible. Try the 2.1 version of the tutorials.\n" );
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

    GLuint VertexArrayID;
    glGenVertexArrays(1, &VertexArrayID);
    glBindVertexArray(VertexArrayID);

    // Create and compile our GLSL program from the shaders
    GLuint programID = LoadShaders( "basic_vertex.glsl", "basic_fragment.glsl" );


    GLuint floorTexture = loadBMP_custom("textures/sea.bmp");
    GLuint metalTexture = loadBMP_custom("textures/metal.bmp");
    GLuint MatrixID = glGetUniformLocation(programID, "MVP");



    GLuint axisProgramID = LoadShaders( "axis_shader.glsl", "axis_fragment.glsl" );
    GLuint axisColorID = glGetUniformLocation(axisProgramID, "axisColor");
    GLuint axisMatrixID = glGetUniformLocation(axisProgramID, "MVP");

    Mesh3DS carrierMesh = load3DS("units/carrier.3ds");
    GLuint carrierVBO;
    glGenBuffers(1, &carrierVBO);
    glBindBuffer(GL_ARRAY_BUFFER, carrierVBO);
    glBufferData(GL_ARRAY_BUFFER, carrierMesh.vertices.size() * sizeof(float), carrierMesh.vertices.data(), GL_STATIC_DRAW);

    GLuint skyProgramID = LoadShaders( "sky_vertex.glsl", "sky_fragment.glsl" );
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



    // Projection matrix : 45° Field of View, 4:3 ratio, display range : 0.1 unit <-> 100 units
    glm::mat4 Projection = glm::perspective(glm::radians(45.0f), (float) 4 / (float)3, 0.1f, 100.0f);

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

    static const GLfloat cubeVertices[] = {
        // Front (z=+5)
        -5.0f,-5.0f, 5.0f, 0.0f,0.0f,  5.0f,-5.0f, 5.0f, 1.0f,0.0f,  5.0f, 5.0f, 5.0f, 1.0f,1.0f,
        -5.0f,-5.0f, 5.0f, 0.0f,0.0f,  5.0f, 5.0f, 5.0f, 1.0f,1.0f, -5.0f, 5.0f, 5.0f, 0.0f,1.0f,
        // Back (z=-5)
        -5.0f,-5.0f,-5.0f, 1.0f,0.0f,  5.0f, 5.0f,-5.0f, 0.0f,1.0f,  5.0f,-5.0f,-5.0f, 0.0f,0.0f,
        -5.0f,-5.0f,-5.0f, 1.0f,0.0f, -5.0f, 5.0f,-5.0f, 1.0f,1.0f,  5.0f, 5.0f,-5.0f, 0.0f,1.0f,
        // Left (x=-5)
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f, -5.0f,-5.0f, 5.0f, 1.0f,0.0f, -5.0f, 5.0f, 5.0f, 1.0f,1.0f,
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f, -5.0f, 5.0f, 5.0f, 1.0f,1.0f, -5.0f, 5.0f,-5.0f, 0.0f,1.0f,
        // Right (x=+5)
         5.0f,-5.0f,-5.0f, 1.0f,0.0f,  5.0f, 5.0f, 5.0f, 0.0f,1.0f,  5.0f,-5.0f, 5.0f, 0.0f,0.0f,
         5.0f,-5.0f,-5.0f, 1.0f,0.0f,  5.0f, 5.0f,-5.0f, 1.0f,1.0f,  5.0f, 5.0f, 5.0f, 0.0f,1.0f,
        // Top (y=+5)
        -5.0f, 5.0f,-5.0f, 0.0f,1.0f, -5.0f, 5.0f, 5.0f, 0.0f,0.0f,  5.0f, 5.0f, 5.0f, 1.0f,0.0f,
        -5.0f, 5.0f,-5.0f, 0.0f,1.0f,  5.0f, 5.0f, 5.0f, 1.0f,0.0f,  5.0f, 5.0f,-5.0f, 1.0f,1.0f,
        // Bottom (y=-5)
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f,  5.0f,-5.0f, 5.0f, 1.0f,1.0f, -5.0f,-5.0f, 5.0f, 0.0f,1.0f,
        -5.0f,-5.0f,-5.0f, 0.0f,0.0f,  5.0f,-5.0f,-5.0f, 1.0f,0.0f,  5.0f,-5.0f, 5.0f, 1.0f,1.0f,
    };

    GLuint cubeVBO;
    glGenBuffers(1, &cubeVBO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);

    // Wireframe mode — uncomment to see triangle topology of all geometry
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    // Or, for an ortho camera :
    //glm::mat4 Projection = glm::ortho(-10.0f,10.0f,-10.0f,10.0f,0.0f,100.0f); // In world coordinates

    glm::vec3 cameraPos   = glm::vec3(0.0f, 0.0f, -10.0f);
    glm::vec3 cameraTarget= glm::vec3(0.0f, 0.0f, 1.0f);
    glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);

    float angle = 0;

    do{
        // Clear the screen. It's not mentioned before Tutorial 02, but it can cause flickering, so it's there nonetheless.
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float cameraSpeed = 0.05f; // adjust as needed
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            cameraPos += glm::vec3(cameraSpeed, 0.0f, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            cameraPos -= glm::vec3(cameraSpeed, 0.0f, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            cameraPos -= glm::vec3(0.0f, 0.0f, cameraSpeed);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            cameraPos += glm::vec3(0.0f, 0.0f, cameraSpeed);
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            cameraPos += glm::vec3(0.0f, cameraSpeed, 0.0f);
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            cameraPos -= glm::vec3(0.0f, cameraSpeed, 0.0f);


        if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS)
            angle += 0.01f;
        if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
            angle -= 0.01f;

        glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0,1,0));
        glm::vec3 rotated = glm::vec3(rot * glm::vec4(cameraTarget, 1.0f));

        glm::mat4 View = glm::lookAt(
            cameraPos,    // Camera position
            cameraPos + rotated, // Look at this point (look from where you are towards that direction, which is similar)
            cameraUp      // Up vector
        );

        // -------------------------------------- Draw sky --------------------------------------
        // Azimuth/declination of camera forward → UV scroll offset (matches original drawSky trick)
        float azimuth = atan2f(rotated.x, rotated.z);
        float declination = asinf(glm::clamp(rotated.y, -1.0f, 1.0f));
        float offset_h = -azimuth / (2.0f * 3.14159265f);
        float offset_v = -declination / (2.0f * 3.14159265f);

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

        // -------------------------------------- Draw floor --------------------------------------
        glUseProgram(programID);
        // Model matrix : an identity matrix (model will be at the origin)
        glm::mat4 Model = glm::mat4(1.0f);
        glm::mat4 mvp = Projection * View * Model; // Remember, matrix multiplication is the other way around
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &mvp[0][0]);

        // Bind texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, floorTexture);
        GLuint texID = glGetUniformLocation(programID, "myTextureSampler");
        glUniform1i(texID, 0);


        // Enable attributes
        glVertexAttrib1f(2, 1.0f);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, vertexbuffer);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));

        // Draw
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
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, metalTexture);
        glUniform1i(glGetUniformLocation(programID, "myTextureSampler"), 0);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glBindBuffer(GL_ARRAY_BUFFER, carrierVBO);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3*sizeof(float)));
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(5*sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, carrierMesh.vertex_count);
        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(2);

        // -------------------------------------- Draw cube at (0,100,0) --------------------------------------
        glUseProgram(programID);
        glm::mat4 cubeModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 10.0f, 0.0f));
        mvp = Projection * View * cubeModel;
        glUniformMatrix4fv(MatrixID, 1, GL_FALSE, &mvp[0][0]);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, metalTexture);
        glUniform1i(glGetUniformLocation(programID, "myTextureSampler"), 0);
        glVertexAttrib1f(2, 1.0f);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));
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