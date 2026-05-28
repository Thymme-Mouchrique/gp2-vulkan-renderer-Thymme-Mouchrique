#pragma once

#include <array>
#include <cstdint>

#include "Camera.h"
#include "Window.h"

class CameraController final
{
public:
    CameraController() = default;

    void printControls() const;

    void handleInput(
        Window& window,
        Camera& camera,
        float deltaTime,
        bool& animateSun,
        int& debugMode,
        float& exposureMultiplier,
        float& iblFactor);

    void updateFpsCounter(float deltaTime);

private:
    bool isKeyPressedOnce(Window& window, int key);

private:
    std::array<bool, 512> m_PreviousKeyStates{};

    bool m_PrintFps = false;
    int m_FpsFrameCounter = 0;
    float m_FpsTimer = 0.0f;
    bool m_CursorCaptured = true;
};