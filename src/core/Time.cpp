#include "core/Time.h"
#include <GLFW/glfw3.h>
#include <algorithm>

float Time::sLastTime = 0.0f;
float Time::sDeltaTime = 0.016f;
float Time::sTotalTime = 0.0f;
int Time::sFPS = 60;
int Time::sFrameCount = 0;
float Time::sFPSTimer = 0.0f;

void Time::init()
{
    sLastTime = static_cast<float>(glfwGetTime());
    sDeltaTime = 0.016f;
    sTotalTime = sLastTime;
    sFPS = 60;
    sFrameCount = 0;
    sFPSTimer = 0.0f;
}

void Time::update()
{
    float currentTime = static_cast<float>(glfwGetTime());
    sDeltaTime = currentTime - sLastTime;
    sLastTime = currentTime;
    sTotalTime = currentTime;

    // Clamp dt to avoid spiral-of-death on frame drops
    sDeltaTime = std::min(sDeltaTime, 0.1f);

    sFrameCount++;
    sFPSTimer += sDeltaTime;
    if (sFPSTimer >= 1.0f)
    {
        sFPS = sFrameCount;
        sFrameCount = 0;
        sFPSTimer -= 1.0f;
    }
}
