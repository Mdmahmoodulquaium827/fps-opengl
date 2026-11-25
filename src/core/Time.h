#pragma once

class Time
{
public:
    static void init();
    static void update();

    static float getDeltaTime() { return sDeltaTime; }
    static float getTotalTime() { return sTotalTime; }
    static int getFPS() { return sFPS; }

private:
    static float sLastTime;
    static float sDeltaTime;
    static float sTotalTime;
    static int sFPS;
    static int sFrameCount;
    static float sFPSTimer;
};
