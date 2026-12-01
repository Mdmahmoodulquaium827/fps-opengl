#include "core/Input.h"

std::array<bool, GLFW_KEY_LAST + 1> Input::sKeys = {};
std::array<bool, GLFW_KEY_LAST + 1> Input::sKeysPressed = {};
std::array<bool, GLFW_KEY_LAST + 1> Input::sKeysReleased = {};

std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> Input::sMouseButtons = {};
std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> Input::sMouseButtonsPressed = {};
std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> Input::sMouseButtonsReleased = {};

float Input::sMouseX = 0.0f;
float Input::sMouseY = 0.0f;
float Input::sLastMouseX = 0.0f;
float Input::sLastMouseY = 0.0f;
float Input::sDeltaX = 0.0f;
float Input::sDeltaY = 0.0f;
float Input::sScrollDelta = 0.0f;
bool Input::sFirstMouse = true;

void Input::init(GLFWwindow* window)
{
    sKeys.fill(false);
    sKeysPressed.fill(false);
    sKeysReleased.fill(false);
    sMouseButtons.fill(false);
    sMouseButtonsPressed.fill(false);
    sMouseButtonsReleased.fill(false);
    sFirstMouse = true;

    glfwSetKeyCallback(window, keyCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetScrollCallback(window, scrollCallback);
}

void Input::newFrame()
{
    sKeysPressed.fill(false);
    sKeysReleased.fill(false);
    sMouseButtonsPressed.fill(false);
    sMouseButtonsReleased.fill(false);
    sDeltaX = 0.0f;
    sDeltaY = 0.0f;
    sScrollDelta = 0.0f;
}

void Input::resetMouseDelta()
{
    sFirstMouse = true;
    sDeltaX = 0.0f;
    sDeltaY = 0.0f;
}

bool Input::isKeyDown(int key)
{
    if (key >= 0 && key <= GLFW_KEY_LAST)
        return sKeys[key];
    return false;
}

bool Input::isKeyPressed(int key)
{
    if (key >= 0 && key <= GLFW_KEY_LAST)
        return sKeysPressed[key];
    return false;
}

bool Input::isKeyReleased(int key)
{
    if (key >= 0 && key <= GLFW_KEY_LAST)
        return sKeysReleased[key];
    return false;
}

bool Input::isMouseButtonDown(int button)
{
    if (button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST)
        return sMouseButtons[button];
    return false;
}

bool Input::isMouseButtonPressed(int button)
{
    if (button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST)
        return sMouseButtonsPressed[button];
    return false;
}

bool Input::isMouseButtonReleased(int button)
{
    if (button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST)
        return sMouseButtonsReleased[button];
    return false;
}

void Input::keyCallback(GLFWwindow* /*window*/, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (key >= 0 && key <= GLFW_KEY_LAST)
    {
        if (action == GLFW_PRESS)
        {
            sKeys[key] = true;
            sKeysPressed[key] = true;
        }
        else if (action == GLFW_RELEASE)
        {
            sKeys[key] = false;
            sKeysReleased[key] = true;
        }
    }
}

void Input::cursorPosCallback(GLFWwindow* /*window*/, double xpos, double ypos)
{
    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);

    if (sFirstMouse)
    {
        sLastMouseX = x;
        sLastMouseY = y;
        sFirstMouse = false;
    }

    sDeltaX += (x - sLastMouseX);
    sDeltaY += (sLastMouseY - y);

    sLastMouseX = x;
    sLastMouseY = y;
    sMouseX = x;
    sMouseY = y;
}

void Input::mouseButtonCallback(GLFWwindow* /*window*/, int button, int action, int /*mods*/)
{
    if (button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST)
    {
        if (action == GLFW_PRESS)
        {
            sMouseButtons[button] = true;
            sMouseButtonsPressed[button] = true;
        }
        else if (action == GLFW_RELEASE)
        {
            sMouseButtons[button] = false;
            sMouseButtonsReleased[button] = true;
        }
    }
}

void Input::scrollCallback(GLFWwindow* /*window*/, double /*xoffset*/, double yoffset)
{
    sScrollDelta += static_cast<float>(yoffset);
}
