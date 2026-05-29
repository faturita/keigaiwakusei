CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I/System/Library/Frameworks/OpenGL.framework/Headers -I/Users/rramele/work/glm/ -framework GLUT -framework OpenGL -framework Cocoa -framework iokit -lglfw3 -lglew -I/usr/local/include/include/ -L/usr/local/lib/ -I../glew-1.13.0/include/ -I../glfw-3.3.2/include/ -L. -L../glew-1.13.0/lib 
TARGET = keigaiwakusei
SRC = src/keigaiwakusei.cpp src/shaderutils.cpp src/openglutils.cpp src/units/BoxVehicle.cpp src/units/SmokeVehicle.cpp src/units/FluidSolver.cpp src/commandline.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

glslViewer: glslViewer.cpp
	$(CXX) $(CXXFLAGS) -o glslViewer glslViewer.cpp

map: map.cpp
	$(CXX) $(CXXFLAGS) -o map map.cpp

clean:
	rm -f $(TARGET)
	rm -f glslViewer
	rm -f map