#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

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

    bool cinematicActive() const { return m_CinematicActive; }
    float cinematicProgress() const;
private:
    struct CinematicKeyframe
    {
        glm::vec3 position;
        float pitchRadians;
        float yawRadians;
        float fovDegrees;
        float durationSeconds;
    };

    bool isKeyPressedOnce(Window& window, int key);

    void startCinematic();
    void stopCinematic();
    void updateCinematic(Camera& camera, float deltaTime);

    static float smoothStep(float t);
    static float lerp(float a, float b, float t);
    static float lerpAngle(float a, float b, float t);

private:
    std::array<bool, 512> m_PreviousKeyStates{};

    bool m_PrintFps = false;
    int m_FpsFrameCounter = 0;
    float m_FpsTimer = 0.0f;
    bool m_CursorCaptured = true;

    bool m_CinematicActive = false;
    int m_CinematicSegment = 0;
    float m_CinematicTimer = 0.0f;

    std::vector<CinematicKeyframe> m_CinematicPath{};
};