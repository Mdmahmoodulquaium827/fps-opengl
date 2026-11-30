#include "core/Window.h"
#include "core/Input.h"
#include <iostream>

Window::~Window()
{
    shutdown();
}

bool Window::init(int width, int height, const std::string& title)
{
    mWidth = width;
    mHeight = height;

    if (!glfwInit())
    {
        std::cerr << "[Window] Failed to initialize GLFW\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // 4x MSAA

    mWindow = glfwCreateWindow(mWidth, mHeight, title.c_str(), nullptr, nullptr);
    if (!mWindow)
    {
        std::cerr << "[Window] Failed to create GLFW window\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(mWindow);
    glfwSetWindowUserPointer(mWindow, this);
    glfwSetFramebufferSizeCallback(mWindow, framebufferSizeCallback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "[Window] Failed to initialize GLAD\n";
        glfwDestroyWindow(mWindow);
        mWindow = nullptr;
        glfwTerminate();
        return false;
    }

    glfwSwapInterval(1); // Enable VSync

    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    int fbWidth, fbHeight;
    glfwGetFramebufferSize(mWindow, &fbWidth, &fbHeight);
    mWidth = fbWidth;
    mHeight = fbHeight;
    glViewport(0, 0, fbWidth, fbHeight);

    return true;
}

void Window::shutdown()
{
    if (mWindow)
    {
        glfwDestroyWindow(mWindow);
        mWindow = nullptr;
        glfwTerminate();
    }
}

bool Window::shouldClose() const
{
    return mWindow && glfwWindowShouldClose(mWindow);
}

void Window::setShouldClose(bool close)
{
    if (mWindow)
        glfwSetWindowShouldClose(mWindow, close ? GLFW_TRUE : GLFW_FALSE);
}

void Window::swapBuffers()
{
    if (mWindow)
        glfwSwapBuffers(mWindow);
}

void Window::pollEvents()
{
    glfwPollEvents();
}

void Window::setCursorCaptured(bool captured)
{
    mCursorCaptured = captured;
    if (mWindow)
    {
        glfwSetInputMode(mWindow, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        if (glfwRawMouseMotionSupported())
        {
            glfwSetInputMode(mWindow, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
        }
        Input::resetMouseDelta();
    }
}

void Window::framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self && width > 0 && height > 0)
    {
        self->mWidth = width;
        self->mHeight = height;
        glViewport(0, 0, width, height);
    }
}
