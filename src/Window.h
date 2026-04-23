#pragma once
#include <GLFW/glfw3.h>
#include <cstdint>

class Window {
public:
    Window(uint32_t width, uint32_t height, const char* title);
    ~Window();

    GLFWwindow* handle() const { return m_Window; }
    bool shouldClose() const;
    void pollEvents();
    bool framebufferResized = false;

private:
    GLFWwindow* m_Window = nullptr;
    static void framebufferResizeCallback(GLFWwindow* window, int width, int height);
};
