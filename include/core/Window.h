#pragma once
#include <string>

struct GLFWwindow;

namespace Engine {

class Window {
public:
    Window(int width, int height, const std::string& title);
    ~Window();

    bool shouldClose() const;
    void pollEvents();
    void swapBuffers();

    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
    float getAspectRatio() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }
    
    GLFWwindow* getHandle() const { return m_window; }

    void setCursorMode(bool locked);
    void setTitle(const std::string& title);

private:
    GLFWwindow* m_window;
    int m_width;
    int m_height;
    std::string m_title;

    static void framebufferResizeCallback(GLFWwindow* window, int width, int height);
};

} // namespace Engine
