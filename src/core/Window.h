#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>

class Window
{
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool init(int width, int height, const std::string& title);
    void shutdown();

    bool shouldClose() const;
    void setShouldClose(bool close);
    void swapBuffers();
    void pollEvents();

    void setCursorCaptured(bool captured);
    bool isCursorCaptured() const { return mCursorCaptured; }

    int getWidth() const { return mWidth; }
    int getHeight() const { return mHeight; }
    float getAspect() const { return static_cast<float>(mWidth) / static_cast<float>(mHeight > 0 ? mHeight : 1); }

    GLFWwindow* getHandle() const { return mWindow; }

private:
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);

    GLFWwindow* mWindow = nullptr;
    int mWidth = 1280;
    int mHeight = 720;
    bool mCursorCaptured = false;
};
