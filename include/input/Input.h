#pragma once
#include "math/Vec3.h"
#include <GLFW/glfw3.h>

struct GLFWwindow;

namespace Engine {

class Input {
public:
    static void init(GLFWwindow* window);
    static void update();

    // Keyboard
    static bool isKeyPressed(int key);
    static bool isKeyJustPressed(int key);
    static bool isKeyReleased(int key);

    // Mouse
    static bool isMouseButtonPressed(int button);
    static bool isMouseButtonJustPressed(int button);
    static Vec3 getMousePosition();
    static Vec3 getMouseDelta();
    static float getScrollDelta();

private:
    static constexpr int KEY_COUNT = GLFW_KEY_LAST + 1;
    static constexpr int MOUSE_BUTTON_COUNT = GLFW_MOUSE_BUTTON_LAST + 1;

    static GLFWwindow* s_window;
    static double s_lastMouseX, s_lastMouseY;
    static double s_mouseX, s_mouseY;
    static float s_scrollDelta;
    static bool s_firstMouse;
    static bool s_keys[KEY_COUNT];
    static bool s_prevKeys[KEY_COUNT];
    static bool s_mouseButtons[MOUSE_BUTTON_COUNT];
    static bool s_prevMouseButtons[MOUSE_BUTTON_COUNT];

    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
};

} // namespace Engine
