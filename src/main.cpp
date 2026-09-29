#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "core/Shader.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

namespace {

constexpr int kWindowWidth = 1024;
constexpr int kWindowHeight = 768;

// Milestone A: one shader, one hardcoded triangle, a spinning model matrix.
const char* kVertexSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

uniform mat4 uMVP;

out vec3 vColor;

void main()
{
    vColor = aColor;
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)";

const char* kFragmentSrc = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;

void main()
{
    FragColor = vec4(vColor, 1.0);
}
)";

struct TriangleMesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
};

TriangleMesh createTriangle()
{
    // CCW in the XY plane, position (3f) + color (3f), interleaved.
    const float vertices[] = {
        // positions        // colors
        -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f,
         0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f,
         0.0f,  0.5f, 0.0f, 0.0f, 0.0f, 1.0f,
    };

    TriangleMesh mesh;
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<const void*>(0));
    // Color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          reinterpret_cast<const void*>(3 * sizeof(float)));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return mesh;
}

} // namespace

int main()
{
    // Initialize GLFW
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    // Request OpenGL 3.3 Core
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    GLFWwindow* window = glfwCreateWindow(
        kWindowWidth,
        kWindowHeight,
        "FPS Game V2",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    // Make OpenGL context current
    glfwMakeContextCurrent(window);

    // Load OpenGL functions using GLAD
    if (!gladLoadGLLoader(
            reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "OpenGL Version: "
              << glGetString(GL_VERSION)
              << '\n';

    // Milestone A: compile the shader, build the triangle mesh.
    Shader shader;
    if (!shader.loadFromSource(kVertexSrc, kFragmentSrc))
    {
        std::cerr << "Failed to load shader\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    TriangleMesh triangle = createTriangle();

    glm::mat4 projection =
        glm::perspective(glm::radians(90.0f),
                         static_cast<float>(kWindowWidth) / static_cast<float>(kWindowHeight),
                         0.1f, 100.0f);
    glm::mat4 view =
        glm::lookAt(glm::vec3(0.0f, 0.0f, 3.0f),   // eye, in front of the triangle
                    glm::vec3(0.0f, 0.0f, 0.0f),   // looking at the origin
                    glm::vec3(0.0f, 1.0f, 0.0f));  // world up

    // Swap interval 1 = VSync; without it the window flickers on some drivers.
    glfwSwapInterval(1);

    // Main loop
    while (!glfwWindowShouldClose(window))
    {
        // Clear screen
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Spin the triangle over time
        const float t = static_cast<float>(glfwGetTime());
        glm::mat4 model = glm::rotate(glm::mat4(1.0f), t, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 mvp = projection * view * model;

        shader.use();
        shader.setMat4("uMVP", mvp);
        glBindVertexArray(triangle.vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // Show frame
        glfwSwapBuffers(window);

        // Process events
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &triangle.vao);
    glDeleteBuffers(1, &triangle.vbo);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
