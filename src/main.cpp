// ============================================================
//  main.cpp — Entry Point & Game Loop
// ============================================================
//  Responsibilities:
//    1. Initialize GLFW window + OpenGL context
//    2. Initialize GLEW (OpenGL function loader)
//    3. Configure OpenGL state (depth test, etc.)
//    4. Run the main game loop with delta-time
//    5. Cleanup and exit
//
//  The main loop follows the standard pattern:
//    processInput(dt) → update(dt) → render() → swapBuffers
// ============================================================

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include "game.h"

// ── Window dimensions ───────────────────────────────────────
static const int SCREEN_WIDTH  = 1280;
static const int SCREEN_HEIGHT = 720;

// ── Global game instance ────────────────────────────────────
Game game;

// ── GLFW callback: window resize ────────────────────────────
void framebufferSizeCallback(GLFWwindow* /*window*/, int width, int height)
{
    glViewport(0, 0, width, height);
    game.screenWidth  = width;
    game.screenHeight = height;
}

// ============================================================
//  main — Program Entry Point
// ============================================================
int main()
{
    // ── 1. Initialize GLFW ──────────────────────────────────
    if (!glfwInit()) {
        std::cerr << "FATAL: Failed to initialize GLFW\n";
        return -1;
    }

    // Request OpenGL 3.3 Core Profile (macOS compatible)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);   // Required on macOS
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);

    // ── 2. Create window ────────────────────────────────────
    GLFWwindow* window = glfwCreateWindow(
        SCREEN_WIDTH, SCREEN_HEIGHT,
        "Going Ball 3D", nullptr, nullptr
    );

    if (!window) {
        std::cerr << "FATAL: Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // Enable V-Sync (1 = sync to monitor refresh rate)
    glfwSwapInterval(1);

    // ── 3. Initialize GLEW ──────────────────────────────────
    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK) {
        std::cerr << "FATAL: GLEW init failed: " << glewGetErrorString(glewErr) << "\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // Clear any spurious GLEW error (known GLEW bug with Core Profile)
    glGetError();

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << "\n";
    std::cout << "GLSL   Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << "\n";
    std::cout << "Renderer:       " << glGetString(GL_RENDERER) << "\n";

    // ── 4. Configure OpenGL state ───────────────────────────
    glEnable(GL_DEPTH_TEST);   // Enable depth buffer for 3D rendering
    glEnable(GL_CULL_FACE);    // Back-face culling for performance
    glCullFace(GL_BACK);

    // ── 5. Initialize game ──────────────────────────────────
    // Use framebuffer size (not window size) for Retina displays
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);

    game.init(window, fbWidth, fbHeight);

    // ── 6. Main game loop ───────────────────────────────────
    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time (time between frames)
        float currentFrame = (float)glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Clamp delta time to prevent physics explosions on lag spikes
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        // ── Frame: Input → Update → Render ──────────────────
        game.processInput(deltaTime);
        game.update(deltaTime);
        game.render();

        // ── Swap front/back buffers and poll window events ──
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // ── 7. Cleanup ──────────────────────────────────────────
    game.cleanup();
    glfwDestroyWindow(window);
    glfwTerminate();

    std::cout << "Game exited cleanly.\n";
    return 0;
}
