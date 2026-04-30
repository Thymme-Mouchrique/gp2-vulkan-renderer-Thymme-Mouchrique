#pragma once
#include <GLFW/glfw3.h>
#include <cstdint>

class Window {
public:
    Window(uint32_t width, uint32_t height, const char* title);
    ~Window();

    GLFWwindow* handle() const { return m_Window; }

    uint32_t width() const { return m_Width; }
    uint32_t height() const { return m_Height; }

    bool shouldClose() const;
    void pollEvents();
    float consumeScrollOffsetY();
    bool framebufferResized = false;

private:
    GLFWwindow* m_Window = nullptr;
    uint32_t m_Width = 0;
    uint32_t m_Height = 0;

    float scrollOffsetY = 0.0f;

    static void scrollCallback(GLFWwindow* window, double xOffset, double yOffset);
    static void framebufferResizeCallback(GLFWwindow* window, int width, int height);
};