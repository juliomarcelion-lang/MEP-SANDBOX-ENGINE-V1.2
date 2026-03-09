cmake_minimum_required(VERSION 3.16)
project(SimpleGameEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Find OpenGL
find_package(OpenGL REQUIRED)

# Add GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.3.10.zip
)
FetchContent_MakeAvailable(glfw)

# Add GLEW
FetchContent_Declare(
    glew
    URL https://github.com/perlmint/glew-cmake/archive/refs/heads/master.zip
)
set(glew-cmake_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(glew-cmake_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(ONLY_LIBS ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glew)

# Add Dear ImGui
FetchContent_Declare(
    imgui
    URL https://github.com/ocornut/imgui/archive/refs/heads/docking.zip
)
FetchContent_MakeAvailable(imgui)

# Build ImGui as a library
add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_lib PUBLIC glfw OpenGL::GL)
target_compile_definitions(imgui_lib PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLEW)

# Engine source files
set(ENGINE_SOURCES
    src/core/Window.cpp
    src/core/Engine.cpp
    src/render/Shader.cpp
    src/render/Renderer.cpp
    src/render/Camera.cpp
    src/render/Mesh.cpp
    src/render/StarField.cpp
    src/render/GlobeRenderer.cpp
    src/scene/Transform.cpp
    src/scene/SceneObject.cpp
    src/scene/Scene.cpp
    src/gizmo/Gizmo.cpp
    src/gizmo/AxisRenderer.cpp
    src/input/Input.cpp
    src/ui/UIManager.cpp
    src/terrain/ChunkedTerrain.cpp
)

# Engine library
add_library(GameEngine STATIC ${ENGINE_SOURCES})
target_include_directories(GameEngine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(GameEngine PUBLIC glfw libglew_static OpenGL::GL imgui_lib)

# Main executable
add_executable(GameApp src/main.cpp)
target_link_libraries(GameApp PRIVATE GameEngine)

# Copy shaders to build directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR}/Release)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR}/Debug)
