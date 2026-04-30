#include "Window.h"
#include <stdexcept>

Window::Window(uint32_t width, uint32_t height, const char* title) :
    m_Height(height),
    m_Width(width)

{
    if (!glfwInit())
        throw std::runtime_error("failed to init GLFW");

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    m_Window = glfwCreateWindow(static_cast<int>(width), static_cast<int>(height), title, nullptr, nullptr);
    if (!m_Window)
        throw std::runtime_error("failed to create GLFW window");

    glfwSetWindowUserPointer(m_Window, this);
    glfwSetFramebufferSizeCallback(m_Window, framebufferResizeCallback);
    glfwSetScrollCallback(m_Window, scrollCallback);
    glfwSetInputMode(m_Window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

Window::~Window() {
    if (m_Window) {
        glfwDestroyWindow(m_Window);
        m_Window = nullptr;
    }
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(m_Window);
}

void Window::pollEvents() {
    glfwPollEvents();
}

void Window::framebufferResizeCallback(GLFWwindow* window, int, int) {
    auto* self = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));
    self->framebufferResized = true;
}
void Window::scrollCallback(GLFWwindow* window, double, double yOffset)
{
    auto* self = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));
    self->scrollOffsetY += static_cast<float>(yOffset);
}

float Window::consumeScrollOffsetY()
{
    float value = scrollOffsetY;
    scrollOffsetY = 0.0f;
    return value;
}