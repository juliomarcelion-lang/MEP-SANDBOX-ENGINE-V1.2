# MEP-SANDBOX-ENGINE-V1.2

## Simple Game Engine

A basic 3D game engine built with C++ and OpenGL, featuring:
- 3D graphics with basic lighting
- XYZ axis visualization
- Scene graph with primitive shapes (parts)
- Transform gizmos for translation, rotation, and scaling

## Features

- **3D Rendering**: Basic OpenGL 3.3 rendering with simple directional lighting
- **Primitive Shapes**: Cube, Sphere, Cylinder, Cone, Plane
- **Camera Control**: WASD + QE movement, right-click drag to rotate, scroll to zoom
- **Object Selection**: Click to select objects in the scene
- **Transform Gizmos**: 
  - **Translate (G)**: Move objects along X, Y, Z axes
  - **Rotate (R)**: Rotate objects around axes
  - **Scale (T)**: Scale objects
- **Grid**: Visual reference grid on the XZ plane
- **Axis Indicator**: Screen-corner axis showing current camera orientation

## Controls

| Key/Action | Description |
|------------|-------------|
| WASD | Move camera forward/left/back/right |
| Q/E | Move camera down/up |
| Shift | Speed boost while moving |
| Right Mouse + Drag | Rotate camera |
| Scroll Wheel | Zoom in/out |
| Left Click | Select object |
| G | Switch to Translate mode |
| R | Switch to Rotate mode |
| T | Switch to Scale mode |
| 1 | Add Cube |
| 2 | Add Sphere |
| 3 | Add Cylinder |
| 4 | Add Cone |
| 5 | Add Plane |
| Delete/Backspace | Delete selected object |
| Escape | Quit |

## Building

### Prerequisites

- CMake 3.16 or higher
- C++17 compiler (MSVC, GCC, Clang)
- OpenGL 3.3 compatible graphics card

### Setup Dependencies

The engine requires GLFW and GLAD. Set them up in the `external` folder:

```bash
# Create external directory
mkdir external
cd external

# Clone GLFW
git clone https://github.com/glfw/glfw.git

# Download GLAD (OpenGL 3.3 Core Profile)
# Visit https://glad.dav1d.de/
# Settings: Language=C/C++, Specification=OpenGL, gl=3.3, Profile=Core
# Download and extract to external/glad/
```

### Directory Structure

```
GameEngine/
├── CMakeLists.txt
├── README.md
├── external/
│   ├── glfw/           # GLFW library
│   └── glad/           # GLAD loader
│       ├── include/
│       │   ├── glad/
│       │   │   └── glad.h
│       │   └── KHR/
│       │       └── khrplatform.h
│       └── src/
│           └── glad.c
├── include/
│   ├── core/
│   ├── render/
│   ├── scene/
│   ├── math/
│   ├── gizmo/
│   └── input/
├── src/
│   ├── core/
│   ├── render/
│   ├── scene/
│   ├── gizmo/
│   ├── input/
│   └── main.cpp
└── shaders/
    ├── default.vert
    ├── default.frag
    ├── line.vert
    ├── line.frag
    ├── gizmo.vert
    └── gizmo.frag
```

### Build Commands

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build
cmake --build . --config Release

# Run
./Release/GameApp.exe  # Windows
./GameApp              # Linux/macOS
```

### Visual Studio

```bash
cmake -G "Visual Studio 17 2022" ..
```

Then open `GameEngine.sln` in Visual Studio.

## Architecture

### Core Components

- **Window**: GLFW window wrapper with OpenGL context
- **Engine**: Main engine class coordinating all systems
- **Input**: Keyboard and mouse input handling

### Rendering

- **Shader**: OpenGL shader program management
- **Mesh**: Vertex buffer management and primitive generation
- **Renderer**: High-level rendering interface
- **Camera**: Perspective camera with controls

### Scene

- **Transform**: Position, rotation, scale with matrix generation
- **SceneObject**: Game object with transform, mesh, and properties
- **Scene**: Object container with selection and picking

### Gizmo

- **Gizmo**: Transform manipulation handles
- **AxisRenderer**: XYZ axis visualization

## Extending the Engine

### Adding a Custom Primitive

```cpp
// In Mesh.h, add to the static methods:
static Mesh createTorus(float radius, float tubeRadius, int segments, const Vec3& color);

// Implement in Mesh.cpp
Mesh Mesh::createTorus(float radius, float tubeRadius, int segments, const Vec3& color) {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    // ... generate vertices and indices
    return Mesh(vertices, indices);
}
```

### Adding Custom Components

```cpp
// Create a custom component
class CustomComponent {
public:
    virtual void update(float deltaTime) = 0;
    virtual void onAttach(SceneObject* object) {}
};

// Attach to SceneObject
class SceneObject {
    std::vector<std::unique_ptr<CustomComponent>> m_components;
public:
    void addComponent(std::unique_ptr<CustomComponent> component);
};
```

## License

MIT License - Feel free to use and modify for your projects.
