#include "CameraController.h"

#include <algorithm>
#include <iostream>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

void CameraController::printControls() const
{
    std::cout << "\n";
    std::cout << "================ Renderer Controls ================\n";

    std::cout << "\nCamera Movement\n";
    std::cout << "W      - Move Forward\n";
    std::cout << "S      - Move Back\n";
    std::cout << "A      - Move Left\n";
    std::cout << "D      - Move Right\n";
    std::cout << "E      - Move Up\n";
    std::cout << "Q      - Move Down\n";
    std::cout << "SHIFT  - Hold while moving to move slower\n";
    std::cout << "LMB    - Capture mouse / look around\n";
    std::cout << "ESC    - Release mouse\n";

    std::cout << "\nRendering Controls\n";
    std::cout << "Numpad + - Increase Exposure\n";
    std::cout << "Numpad - - Decrease Exposure\n";
    std::cout << "I        - Increase IBL Factor\n";
    std::cout << "K        - Decrease IBL Factor\n";
    std::cout << "L        - Toggle Sun Animation\n";

    std::cout << "\nDebug Visualization\n";
    std::cout << "F1  - Final Render\n";
    std::cout << "F2  - World position buffer\n";
    std::cout << "F3  - Normal Buffer\n";
    std::cout << "F4  - Albedo Buffer\n";
    std::cout << "F5  - Material Properties\n";
    std::cout << "F6  - Metallic Visualization\n";
    std::cout << "F7  - Roughness Visualization\n";
    std::cout << "F8  - Alpha Channel\n";
    std::cout << "F9  - Shadow Visibility\n";
    std::cout << "F10 - Toggle FPS printing\n";
    std::cout << "\n===================================================\n\n";
}

void CameraController::handleInput(
    Window& window,
    Camera& camera,
    float deltaTime,
    bool& animateSun,
    int& debugMode,
    float& exposureMultiplier,
    float& iblFactor)
{
    const float exposureSpeed = 1.5f;
    const float iblSpeed = 0.5f;

    if (glfwGetKey(window.handle(), GLFW_KEY_KP_ADD) == GLFW_PRESS)
    {
        exposureMultiplier += exposureSpeed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS)
    {
        exposureMultiplier -= exposureSpeed * deltaTime;
    }

    exposureMultiplier = std::clamp(exposureMultiplier, 0.05f, 10.0f);

    if (glfwGetKey(window.handle(), GLFW_KEY_I) == GLFW_PRESS)
    {
        iblFactor += iblSpeed * deltaTime;
    }

    if (glfwGetKey(window.handle(), GLFW_KEY_K) == GLFW_PRESS)
    {
        iblFactor -= iblSpeed * deltaTime;
    }

    iblFactor = std::clamp(iblFactor, 0.05f, 2.0f);

    if (isKeyPressedOnce(window, GLFW_KEY_L))
    {
        animateSun = !animateSun;
    }

    if (isKeyPressedOnce(window, GLFW_KEY_F10))
    {
        m_PrintFps = !m_PrintFps;
        m_FpsFrameCounter = 0;
        m_FpsTimer = 0.0f;

        std::cout << "FPS print: "
            << (m_PrintFps ? "enabled" : "disabled")
            << '\n';
    }

    auto setDebugMode = [&](int mode, const char* name)
        {
            debugMode = mode;
            std::cout << "Debug mode: " << name << '\n';
        };

    if (isKeyPressedOnce(window, GLFW_KEY_F1)) setDebugMode(0, "Final render");
    if (isKeyPressedOnce(window, GLFW_KEY_F2)) setDebugMode(1, "Position buffer");
    if (isKeyPressedOnce(window, GLFW_KEY_F3)) setDebugMode(2, "Normal buffer");
    if (isKeyPressedOnce(window, GLFW_KEY_F4)) setDebugMode(3, "Albedo buffer");
    if (isKeyPressedOnce(window, GLFW_KEY_F5)) setDebugMode(4, "Material properties");
    if (isKeyPressedOnce(window, GLFW_KEY_F6)) setDebugMode(5, "Metallic");
    if (isKeyPressedOnce(window, GLFW_KEY_F7)) setDebugMode(6, "Roughness");
    if (isKeyPressedOnce(window, GLFW_KEY_F8)) setDebugMode(7, "Alpha channel");
    if (isKeyPressedOnce(window, GLFW_KEY_F9)) setDebugMode(8, "Shadow visibility");

    camera.updateMouseLook(window);
    camera.updateMovement(window, deltaTime);
}

void CameraController::updateFpsCounter(float deltaTime)
{
    ++m_FpsFrameCounter;
    m_FpsTimer += deltaTime;

    if (m_FpsTimer >= 1.0f)
    {
        if (m_PrintFps)
        {
            const float fps = static_cast<float>(m_FpsFrameCounter) / m_FpsTimer;
            const float frameTimeMs = 1000.0f / fps;

            std::cout << "FPS: " << fps
                << " | Frame time: " << frameTimeMs
                << " ms"
                << std::endl;
        }

        m_FpsFrameCounter = 0;
        m_FpsTimer = 0.0f;
    }
}

bool CameraController::isKeyPressedOnce(Window& window, int key)
{
    if (key < 0 || key >= static_cast<int>(m_PreviousKeyStates.size()))
    {
        return false;
    }

    const bool isPressed =
        glfwGetKey(window.handle(), key) == GLFW_PRESS;

    const bool wasPressed =
        m_PreviousKeyStates[static_cast<size_t>(key)];

    m_PreviousKeyStates[static_cast<size_t>(key)] = isPressed;

    return isPressed && !wasPressed;
}