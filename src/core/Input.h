#pragma once

#include <GLFW/glfw3.h>
#include <array>

class Input
{
public:
    static void init(GLFWwindow* window);
    static void newFrame();
    static void resetMouseDelta();

    static bool isKeyDown(int key);
    static bool isKeyPressed(int key);
    static bool isKeyReleased(int key);

    static bool isMouseButtonDown(int button);
    static bool isMouseButtonPressed(int button);
    static bool isMouseButtonReleased(int button);

    static float getMouseX() { return sMouseX; }
    static float getMouseY() { return sMouseY; }
    static float getMouseDeltaX() { return sDeltaX; }
    static float getMouseDeltaY() { return sDeltaY; }
    static float getScrollDelta() { return sScrollDelta; }

private:
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

    static std::array<bool, GLFW_KEY_LAST + 1> sKeys;
    static std::array<bool, GLFW_KEY_LAST + 1> sKeysPressed;
    static std::array<bool, GLFW_KEY_LAST + 1> sKeysReleased;

    static std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> sMouseButtons;
    static std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> sMouseButtonsPressed;
    static std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> sMouseButtonsReleased;

    static float sMouseX;
    static float sMouseY;
    static float sLastMouseX;
    static float sLastMouseY;
    static float sDeltaX;
    static float sDeltaY;
    static float sScrollDelta;
    static bool sFirstMouse;
};
