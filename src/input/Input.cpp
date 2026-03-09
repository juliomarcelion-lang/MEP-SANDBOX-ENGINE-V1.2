#include "input/Input.h"
#include <GLFW/glfw3.h>
#include <cstring>

namespace Engine {

GLFWwindow* Input::s_window = nullptr;
double Input::s_lastMouseX = 0;
double Input::s_lastMouseY = 0;
double Input::s_mouseX = 0;
double Input::s_mouseY = 0;
float Input::s_scrollDelta = 0;
bool Input::s_firstMouse = true;
bool Input::s_keys[Input::KEY_COUNT] = {false};
bool Input::s_prevKeys[Input::KEY_COUNT] = {false};
bool Input::s_mouseButtons[Input::MOUSE_BUTTON_COUNT] = {false};
bool Input::s_prevMouseButtons[Input::MOUSE_BUTTON_COUNT] = {false};

void Input::init(GLFWwindow* window) {
    s_window = window;
    glfwSetScrollCallback(window, scrollCallback);
    // Keyboard/mouse button state is polled every frame in update().
    // Keeping only scroll callback avoids conflicts with backend callback chaining.
    glfwGetCursorPos(window, &s_mouseX, &s_mouseY);
    s_lastMouseX = s_mouseX;
    s_lastMouseY = s_mouseY;
}

void Input::update() {
    // Update previous state
    std::memcpy(s_prevKeys, s_keys, sizeof(s_keys));
    std::memcpy(s_prevMouseButtons, s_mouseButtons, sizeof(s_mouseButtons));

    // Poll key/button states directly from GLFW each frame.
    // This makes just-pressed detection robust even if other libraries install callbacks.
    for (int key = 0; key < KEY_COUNT; ++key) {
        int state = glfwGetKey(s_window, key);
        s_keys[key] = (state == GLFW_PRESS || state == GLFW_REPEAT);
    }
    for (int button = 0; button < MOUSE_BUTTON_COUNT; ++button) {
        int state = glfwGetMouseButton(s_window, button);
        s_mouseButtons[button] = (state == GLFW_PRESS);
    }

    // Update mouse position
    s_lastMouseX = s_mouseX;
    s_lastMouseY = s_mouseY;
    glfwGetCursorPos(s_window, &s_mouseX, &s_mouseY);

    if (s_firstMouse) {
        s_lastMouseX = s_mouseX;
        s_lastMouseY = s_mouseY;
        s_firstMouse = false;
    }

}

bool Input::isKeyPressed(int key) {
    if (key < 0 || key >= KEY_COUNT) return false;
    return s_keys[key];
}

bool Input::isKeyJustPressed(int key) {
    if (key < 0 || key >= KEY_COUNT) return false;
    return s_keys[key] && !s_prevKeys[key];
}

bool Input::isKeyReleased(int key) {
    if (key < 0 || key >= KEY_COUNT) return false;
    return !s_keys[key] && s_prevKeys[key];
}

bool Input::isMouseButtonPressed(int button) {
    if (button < 0 || button >= MOUSE_BUTTON_COUNT) return false;
    return s_mouseButtons[button];
}

bool Input::isMouseButtonJustPressed(int button) {
    if (button < 0 || button >= MOUSE_BUTTON_COUNT) return false;
    return s_mouseButtons[button] && !s_prevMouseButtons[button];
}

Vec3 Input::getMousePosition() {
    return Vec3(static_cast<float>(s_mouseX), static_cast<float>(s_mouseY), 0);
}

Vec3 Input::getMouseDelta() {
    return Vec3(
        static_cast<float>(s_mouseX - s_lastMouseX),
        static_cast<float>(s_mouseY - s_lastMouseY),
        0
    );
}

float Input::getScrollDelta() {
    float delta = s_scrollDelta;
    s_scrollDelta = 0.0f;
    return delta;
}

void Input::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    s_scrollDelta = static_cast<float>(yoffset);
}

void Input::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)window;
    (void)scancode;
    (void)mods;
    if (key < 0 || key >= KEY_COUNT) return;
    s_keys[key] = (action != GLFW_RELEASE);
}

void Input::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    (void)window;
    (void)mods;
    if (button < 0 || button >= MOUSE_BUTTON_COUNT) return;
    s_mouseButtons[button] = (action != GLFW_RELEASE);
}

} // namespace Engine
