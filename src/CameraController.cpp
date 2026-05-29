#include "CameraController.h"

#include <algorithm>
#include <iostream>
#include <cmath>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <glm/gtc/constants.hpp>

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
    std::cout << "F11 - Toggle Cinematic Camera\n";
    std::cout << "F12 - Toggle Fullscreen\n";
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
    if (isKeyPressedOnce(window, GLFW_KEY_P))
    {
        const glm::vec3 pos = camera.position();

        std::cout
            << "Camera keyframe:\n"
            << "m_CinematicPath.push_back({\n"
            << "    glm::vec3("
            << pos.x << "f, "
            << pos.y << "f, "
            << pos.z << "f),\n"
            << "    glm::radians("
            << glm::degrees(camera.pitch()) << "f),\n"
            << "    glm::radians("
            << glm::degrees(camera.yaw()) << "f),\n"
            << "    "
            << camera.fov() << "f,\n"
            << "    3.0f\n"
            << "});\n";
    }
    if (isKeyPressedOnce(window, GLFW_KEY_F11))
    {
        if (m_CinematicActive)
        {
            stopCinematic();
        }
        else
        {
            startCinematic();
        }
    }
    if (isKeyPressedOnce(window, GLFW_KEY_F))
    {
        window.toggleFullscreen();

        std::cout << "Fullscreen: "
            << (window.isFullscreen() ? "enabled" : "disabled")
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

    if (m_CinematicActive)
    {
        updateCinematic(camera, deltaTime);
        return;
    }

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

void CameraController::startCinematic()
{
    m_CinematicActive = true;
    m_CinematicSegment = 0;
    m_CinematicTimer = 0.0f;

    m_CinematicPath.clear();

    m_CinematicPath.clear();

    m_CinematicPath.push_back({
        glm::vec3(-10.0f, 1.3f, 0.0f),
        glm::radians(0.0f),
        glm::radians(0.0f),
        60.0f,
        8.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(5.5f, 1.3f, 0.0f),
        glm::radians(0.0f),
        glm::radians(0.0f),
        60.0f,
        5.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(4.5f, 2.8f, 1.5f),
        glm::radians(-14.0f),
        glm::radians(-30.0f),
        60.0f,
        5.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(10.0f, 5.0f, -4.0f),
        glm::radians(-2.0f),
        glm::radians(180.0f),
        60.0f,
        10.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(10.0f, 5.0f, 3.5f),
        glm::radians(-2.0f),
        glm::radians(180.0f),
        60.0f,
        5.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(2.0f, 5.8f, -4.0f),
        glm::radians(-22.0f),
        glm::radians(25.0f),
        58.0f,
        4.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(-8.0f, 8.0f, -0.25f),
        glm::radians(-20.0f),
        glm::radians(0.0f),
        60.0f,
        10.0f
        });

    m_CinematicPath.push_back({
        glm::vec3(3.0f, 8.0f, -0.25f),
        glm::radians(-20.0f),
        glm::radians(0.0f),
        60.0f,
        4.0f
        });
    
    //start pos
    m_CinematicPath.push_back({
        glm::vec3(-10.0f, 1.3f, 0.0f),
        glm::radians(0.0f),
        glm::radians(0.0f),
        60.0f,
        5.0f
        });

    std::cout << "Cinematic camera: started\n";
}

void CameraController::stopCinematic()
{
    m_CinematicActive = false;
    m_CinematicSegment = 0;
    m_CinematicTimer = 0.0f;

    std::cout << "Cinematic camera: stopped\n";
}

void CameraController::updateCinematic(Camera& camera, float deltaTime)
{
    if (m_CinematicPath.size() < 2)
    {
        stopCinematic();
        return;
    }

    if (m_CinematicSegment >= static_cast<int>(m_CinematicPath.size()) - 1)
    {
        stopCinematic();
        return;
    }

    const CinematicKeyframe& from = m_CinematicPath[static_cast<size_t>(m_CinematicSegment)];
    const CinematicKeyframe& to = m_CinematicPath[static_cast<size_t>(m_CinematicSegment + 1)];

    m_CinematicTimer += deltaTime;

    float t = m_CinematicTimer / std::max(from.durationSeconds, 0.001f);

    if (t >= 1.0f)
    {
        camera.setPosition(to.position);
        camera.setRotation(to.pitchRadians, to.yawRadians);
        camera.setFov(to.fovDegrees);

        ++m_CinematicSegment;
        m_CinematicTimer = 0.0f;

        if (m_CinematicSegment >= static_cast<int>(m_CinematicPath.size()) - 1)
        {
            stopCinematic();
        }

        return;
    }

    t = smoothStep(std::clamp(t, 0.0f, 1.0f));

    const glm::vec3 position =
        from.position * (1.0f - t) +
        to.position * t;

    const float pitch = lerp(from.pitchRadians, to.pitchRadians, t);
    const float yaw = lerpAngle(from.yawRadians, to.yawRadians, t);
    const float fov = lerp(from.fovDegrees, to.fovDegrees, t);

    camera.setPosition(position);
    camera.setRotation(pitch, yaw);
    camera.setFov(fov);
}

float CameraController::smoothStep(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float CameraController::lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

float CameraController::lerpAngle(float a, float b, float t)
{
    float difference = b - a;

    while (difference > glm::pi<float>())
    {
        difference -= glm::two_pi<float>();
    }

    while (difference < -glm::pi<float>())
    {
        difference += glm::two_pi<float>();
    }

    return a + difference * t;
}

float CameraController::cinematicProgress() const
{
    if (m_CinematicPath.size() < 2)
    {
        return 0.0f;
    }

    float totalDuration = 0.0f;

    for (size_t i = 0; i + 1 < m_CinematicPath.size(); ++i)
    {
        totalDuration += m_CinematicPath[i].durationSeconds;
    }

    if (totalDuration <= 0.001f)
    {
        return 0.0f;
    }

    float elapsed = 0.0f;

    for (int i = 0; i < m_CinematicSegment; ++i)
    {
        elapsed += m_CinematicPath[static_cast<size_t>(i)].durationSeconds;
    }

    elapsed += m_CinematicTimer;

    return std::clamp(elapsed / totalDuration, 0.0f, 1.0f);
}