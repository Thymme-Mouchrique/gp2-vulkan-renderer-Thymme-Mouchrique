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

void Window::framebufferResizeCallback(GLFWwindow* window, int width, int height)
{
    auto* self = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));

    self->m_Width = static_cast<uint32_t>(width);
    self->m_Height = static_cast<uint32_t>(height);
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

void Window::toggleFullscreen()
{
    m_IsFullscreen = !m_IsFullscreen;

    if (m_IsFullscreen)
    {
        glfwGetWindowPos(m_Window, &m_WindowedX, &m_WindowedY);
        glfwGetWindowSize(m_Window, &m_WindowedWidth, &m_WindowedHeight);

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();

        if (!monitor)
        {
            m_IsFullscreen = false;
            return;
        }

        const GLFWvidmode* mode = glfwGetVideoMode(monitor);

        if (!mode)
        {
            m_IsFullscreen = false;
            return;
        }

        glfwSetWindowMonitor(
            m_Window,
            monitor,
            0,
            0,
            mode->width,
            mode->height,
            mode->refreshRate);

        m_Width = static_cast<uint32_t>(mode->width);
        m_Height = static_cast<uint32_t>(mode->height);
    }
    else
    {
        glfwSetWindowMonitor(
            m_Window,
            nullptr,
            m_WindowedX,
            m_WindowedY,
            m_WindowedWidth,
            m_WindowedHeight,
            0);

        m_Width = static_cast<uint32_t>(m_WindowedWidth);
        m_Height = static_cast<uint32_t>(m_WindowedHeight);
    }

    framebufferResized = true;
}