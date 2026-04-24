#include <vulkan/vulkan.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>

#include "Window.h"
#include "Instance.h"
#include "PhysicalDevice.h"
#include "LogicalDevice.h"
#include "Renderer.h"
#include "VulkanGlobals.h"

constexpr uint32_t WIDTH = 1080;
constexpr uint32_t HEIGHT = 720;

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

class Application
{
public:
    void run()
    {
        initVulkan();
        mainLoop();
        cleanup();
    }

private:
    Window m_Window{ WIDTH, HEIGHT, "Vulkan" };
    Instance m_Instance{ enableValidationLayers };

    VkSurfaceKHR m_Surface = VK_NULL_HANDLE;

    PhysicalDevice m_PhysicalDevice{};
    LogicalDevice m_LogicalDevice{};
    std::unique_ptr<Renderer> m_Renderer{};

private:
    void initVulkan()
    {
        createSurface();

        m_PhysicalDevice = PhysicalDevice(m_Instance.handle(), m_Surface);

        m_LogicalDevice = LogicalDevice(
            m_PhysicalDevice,
            deviceExtensions,
            enableValidationLayers
        );

        m_Renderer = std::make_unique<Renderer>(
            m_Window,
            m_Instance,
            m_PhysicalDevice,
            m_LogicalDevice,
            m_Surface
        );
    }

    void mainLoop()
    {
        while (!m_Window.shouldClose())
        {
            m_Window.pollEvents();
            m_Renderer->drawFrame();
        }

        vkDeviceWaitIdle(m_LogicalDevice.handle());
    }

    void cleanup()
    {
        if (m_Renderer)
        {
            m_Renderer->cleanup();
            m_Renderer.reset();
        }

        if (m_Surface != VK_NULL_HANDLE)
        {
            vkDestroySurfaceKHR(m_Instance.handle(), m_Surface, nullptr);
            m_Surface = VK_NULL_HANDLE;
        }
    }

    void createSurface()
    {
        if (glfwCreateWindowSurface(
            m_Instance.handle(),
            m_Window.handle(),
            nullptr,
            &m_Surface) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create window surface!");
        }
    }
};

int main()
{
    Application app;

    try
    {
        app.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}