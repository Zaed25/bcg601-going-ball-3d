// ============================================================
//  game.cpp — Game Orchestrator Implementation
// ============================================================
//  This is the heart of the game. It coordinates:
//    1. Input processing (keyboard → ball movement)
//    2. Game logic update (physics, collisions, scoring)
//    3. Rendering pipeline (sky → 3D scene → UI overlay)
//    4. State transitions (menu → play → game over → restart)
// ============================================================
#include "game.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <iostream>
#include <cmath>
#include <string>

// ============================================================
//  Sphere–AABB Collision Detection
// ============================================================
//  Tests if a sphere (center + radius) intersects an axis-aligned
//  bounding box (center + half-extents).
//
//  Algorithm:
//    1. Find the closest point on the AABB to the sphere center
//       by clamping the sphere center to the AABB bounds.
//    2. Compute distance² from that closest point to sphere center.
//    3. If distance² < radius², they intersect.
//
//  This is exact for AABB and gives accurate collision detection.
static bool sphereAABBCollision(const glm::vec3& sphereCenter, float sphereRadius,
                                 const glm::vec3& boxCenter, const glm::vec3& boxHalf)
{
    // Clamp sphere center to AABB bounds → closest point on box
    glm::vec3 closestPoint;
    closestPoint.x = glm::clamp(sphereCenter.x, boxCenter.x - boxHalf.x, boxCenter.x + boxHalf.x);
    closestPoint.y = glm::clamp(sphereCenter.y, boxCenter.y - boxHalf.y, boxCenter.y + boxHalf.y);
    closestPoint.z = glm::clamp(sphereCenter.z, boxCenter.z - boxHalf.z, boxCenter.z + boxHalf.z);

    // Distance² from closest point to sphere center
    glm::vec3 diff = closestPoint - sphereCenter;
    float dist2 = glm::dot(diff, diff);

    return dist2 < (sphereRadius * sphereRadius);
}

// ============================================================
//  Sphere–Sphere Collision Detection
// ============================================================
//  Two spheres intersect when the distance between their centers
//  is less than the sum of their radii.
static bool sphereSphereCollision(const glm::vec3& c1, float r1,
                                   const glm::vec3& c2, float r2)
{
    glm::vec3 diff = c1 - c2;
    float dist2 = glm::dot(diff, diff);
    float rSum  = r1 + r2;
    return dist2 < (rSum * rSum);
}

// ============================================================
//  Initialize all game subsystems
// ============================================================
void Game::init(GLFWwindow* win, int width, int height)
{
    window       = win;
    screenWidth  = width;
    screenHeight = height;

    std::cout << "[Game] Initializing...\n";

    // ── Load shaders ────────────────────────────────────────
    objectShader = Shader("shaders/object.vert", "shaders/object.frag");
    textShader   = Shader("shaders/text.vert",   "shaders/text.frag");
    skyShader    = Shader("shaders/sky.vert",     "shaders/sky.frag");

    // ── Initialize entities ─────────────────────────────────
    ball.init();
    track.init();
    track.generate(12);   // Seed the endless runner with an initial chunk

    // ── Sky background (empty VAO for fullscreen triangle) ──
    glGenVertexArrays(1, &skyVAO);

    // ── Text renderer (use macOS system font) ───────────────
    // Try common macOS font paths
    std::vector<std::string> fontPaths = {
        "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/SFCompact.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/Library/Fonts/Arial Unicode.ttf",
        "assets/fonts/font.ttf"
    };

    for (const auto& path : fontPaths) {
        textRenderer.init(path, 48);
        if (textRenderer.initialized) break;
    }

    if (!textRenderer.initialized) {
        std::cerr << "[Game] WARNING: No suitable font found. Text will not render.\n";
    }

    // ── Audio system ────────────────────────────────────────
    audioManager.init();
    audioManager.loadAssets("assets");

    // ── Set initial state ───────────────────────────────────
    state = GameState::MENU;
    score = 0;
    gameTime = 0.0f;

    std::cout << "[Game] Initialization complete.\n";
}

// ============================================================
//  Process Keyboard Input
// ============================================================
void Game::processInput(float dt)
{
    bool jumpDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;

    // ESC always quits
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if (state == GameState::PLAYING) {
            state = GameState::MENU;
            audioManager.stopBGM();
            return;
        }
        glfwSetWindowShouldClose(window, true);
    }

    switch (state) {
        case GameState::MENU:
            // ENTER starts the game
            if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS) {
                resetGame();
                state = GameState::PLAYING;
                audioManager.playBGM();
            }
            break;

        case GameState::PLAYING: {
            // Left/right movement
            float lr = 0.0f;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
                lr = -1.0f;
            }
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
                lr = 1.0f;
            }

            // Endless mode ramps the base speed up over time.
            float baseSpeed = std::min(12.0f + gameTime * 0.35f, 24.0f);

            // Speed boost / slow down
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
                ball.forwardSpeed = baseSpeed + 4.5f;
            } else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS ||
                       glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
                ball.forwardSpeed = std::max(7.0f, baseSpeed - 4.0f);
            } else {
                ball.forwardSpeed = baseSpeed;
            }

            if (jumpDown && !jumpKeyWasDown) {
                ball.jump();
            }

            ball.update(dt, lr);
            break;
        }

        case GameState::GAME_OVER:
            // R restarts the game
            if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
                resetGame();
                state = GameState::PLAYING;
                audioManager.playBGM();
            }
            break;
    }

    jumpKeyWasDown = jumpDown;
}

// ============================================================
//  Update Game Logic
// ============================================================
void Game::update(float dt)
{
    if (state != GameState::PLAYING) return;

    gameTime += dt;
    track.updateStreaming(ball.position.z);

    // ── Track collision: land on segments, or drop if none exist ─────
    int segIdx = track.getSegmentAt(ball.position.x, ball.position.z);

    if (segIdx < 0) {
        if (!ball.isAirborne()) {
            ball.startFalling();
        }
    } else {
        float surfaceY = track.segments[segIdx].topY() + ball.radius;

        if (ball.isAirborne()) {
            // Land only while descending and close enough to the segment top.
            if (ball.velocity.y <= 0.0f && ball.position.y <= surfaceY + 0.15f) {
                ball.land(surfaceY);
            }
        } else {
            ball.position.y = surfaceY;
        }
    }

    // ── Check if ball has died from falling ─────────────────
    if (!ball.isAlive) {
        state = GameState::GAME_OVER;
        audioManager.stopBGM();
        audioManager.playGameOver();
        return;
    }

    // ── Collision detection ─────────────────────────────────
    checkCollisions();

    // ── Camera follow ───────────────────────────────────────
    camera.follow(ball.position, dt);
}

// ============================================================
//  Collision Detection — Obstacles & Collectibles
// ============================================================
void Game::checkCollisions()
{
    for (auto& seg : track.segments) {
        // ── Ball vs Obstacles (sphere–AABB) ─────────────────
        for (auto& obs : seg.obstacles) {
            if (sphereAABBCollision(ball.position, ball.radius,
                                     obs.position, obs.halfExtents)) {
                // Hit an obstacle → Game Over
                ball.isAlive = false;
                state = GameState::GAME_OVER;
                audioManager.stopBGM();
                audioManager.playObstacleHit();
                audioManager.playGameOver();
                return;
            }
        }

        // ── Ball vs Collectibles (sphere–sphere) ────────────
        for (auto& col : seg.collectibles) {
            if (col.collected) continue;

            if (sphereSphereCollision(ball.position, ball.radius,
                                      col.position, col.radius)) {
                col.collected = true;
                score += 10;
                audioManager.playCoinCollect();
            }
        }
    }
}

// ============================================================
//  Reset game to initial state
// ============================================================
void Game::resetGame()
{
    ball.reset();
    track.generate(12);
    camera.position = glm::vec3(0.0f, 8.0f, -12.0f);
    camera.target   = glm::vec3(0.0f, 0.0f, 5.0f);
    score = 0;
    gameTime = 0.0f;
    jumpKeyWasDown = false;
    audioManager.stopBGM();
}

// ============================================================
//  Render — Full Frame
// ============================================================
//  Rendering order:
//    1. Clear buffers
//    2. Sky background (fullscreen gradient, depth ≈ far plane)
//    3. 3D scene (track, obstacles, collectibles, ball)
//    4. 2D UI overlay (text: score, menu, game over)
void Game::render()
{
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ── 1. Sky background ───────────────────────────────────
    renderSky();

    // ── 2. 3D Scene ─────────────────────────────────────────
    renderScene();

    // ── 3. UI Overlay ───────────────────────────────────────
    renderUI();
}

// ============================================================
//  Render Sky Background
// ============================================================
void Game::renderSky()
{
    // Disable depth writing so the sky doesn't interfere with scene depth
    glDepthMask(GL_FALSE);
    skyShader.use();

    glBindVertexArray(skyVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);   // Fullscreen triangle via gl_VertexID
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
}

// ============================================================
//  Render 3D Scene (Track + Ball)
// ============================================================
void Game::renderScene()
{
    // ── Set up projection and view matrices ─────────────────
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float)screenWidth / (float)screenHeight,
        0.1f, 200.0f
    );
    glm::mat4 view = camera.getViewMatrix();

    // ── Configure object shader ─────────────────────────────
    objectShader.use();
    objectShader.setMat4("projection", projection);
    objectShader.setMat4("view", view);

    // Directional light coming from upper-right-front
    objectShader.setVec3("lightDir", glm::normalize(glm::vec3(0.5f, 1.0f, 0.3f)));
    objectShader.setVec3("lightColor", glm::vec3(1.0f, 0.95f, 0.9f));
    objectShader.setVec3("viewPos", camera.position);

    // ── Render track (segments + obstacles + collectibles) ──
    track.render(objectShader, gameTime);

    // ── Render ball ─────────────────────────────────────────
    ball.render(objectShader);
}

// ============================================================
//  Render 2D UI Overlay
// ============================================================
void Game::renderUI()
{
    if (!textRenderer.initialized) return;

    // ── Switch to 2D orthographic rendering ─────────────────
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Orthographic projection in screen pixels
    glm::mat4 ortho = glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
    textShader.use();
    textShader.setMat4("projection", ortho);

    switch (state) {
        case GameState::MENU: {
            // ── Title ───────────────────────────────────────
            std::string title = "GOING BALL 3D";
            float tw = textRenderer.measureWidth(title, 1.2f);
            textRenderer.renderText(textShader, title,
                (screenWidth - tw) * 0.5f, screenHeight * 0.65f,
                1.2f, glm::vec3(0.1f, 0.85f, 0.95f));

            std::string mode = "ENDLESS MODE";
            float mw = textRenderer.measureWidth(mode, 0.5f);
            textRenderer.renderText(textShader, mode,
                (screenWidth - mw) * 0.5f, screenHeight * 0.54f,
                0.5f, glm::vec3(1.0f, 0.84f, 0.0f));

            // ── Instruction ─────────────────────────────────
            std::string instr = "Press ENTER to Start";
            float iw = textRenderer.measureWidth(instr, 0.6f);
            // Pulsing alpha effect
            float alpha = 0.5f + 0.5f * sinf((float)glfwGetTime() * 3.0f);
            textRenderer.renderText(textShader, instr,
                (screenWidth - iw) * 0.5f, screenHeight * 0.40f,
                0.6f, glm::vec3(1.0f, 1.0f, 1.0f) * alpha);

            // ── Controls info ───────────────────────────────
            std::string ctrl = "A/D or Arrows Move  |  W/S Adjust Speed  |  SPACE Jump";
            float cw = textRenderer.measureWidth(ctrl, 0.35f);
            textRenderer.renderText(textShader, ctrl,
                (screenWidth - cw) * 0.5f, screenHeight * 0.25f,
                0.35f, glm::vec3(0.7f, 0.7f, 0.7f));
            break;
        }

        case GameState::PLAYING: {
            // ── Score display (top-left) ────────────────────
            std::string scoreStr = "Score: " + std::to_string(score);
            textRenderer.renderText(textShader, scoreStr,
                25.0f, screenHeight - 50.0f,
                0.6f, glm::vec3(1.0f, 0.84f, 0.0f));

            int speedDisplay = (int)std::round(ball.forwardSpeed);
            std::string speedStr = "Speed: " + std::to_string(speedDisplay);
            textRenderer.renderText(textShader, speedStr,
                25.0f, screenHeight - 90.0f,
                0.45f, glm::vec3(0.75f, 0.9f, 1.0f));
            break;
        }

        case GameState::GAME_OVER: {
            // ── Game Over title ─────────────────────────────
            std::string go = "GAME OVER";
            float gow = textRenderer.measureWidth(go, 1.3f);
            textRenderer.renderText(textShader, go,
                (screenWidth - gow) * 0.5f, screenHeight * 0.65f,
                1.3f, glm::vec3(0.95f, 0.15f, 0.15f));

            // ── Final score ─────────────────────────────────
            std::string sc = "Final Score: " + std::to_string(score);
            float scw = textRenderer.measureWidth(sc, 0.7f);
            textRenderer.renderText(textShader, sc,
                (screenWidth - scw) * 0.5f, screenHeight * 0.48f,
                0.7f, glm::vec3(1.0f, 0.84f, 0.0f));

            // ── Restart instruction ─────────────────────────
            std::string rst = "Press R to Restart  |  ESC to Quit";
            float rw = textRenderer.measureWidth(rst, 0.5f);
            float alpha = 0.5f + 0.5f * sinf((float)glfwGetTime() * 3.0f);
            textRenderer.renderText(textShader, rst,
                (screenWidth - rw) * 0.5f, screenHeight * 0.32f,
                0.5f, glm::vec3(1.0f, 1.0f, 1.0f) * alpha);
            break;
        }
    }

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}

// ============================================================
//  Cleanup all game resources
// ============================================================
void Game::cleanup()
{
    ball.cleanup();
    track.cleanup();
    textRenderer.cleanup();
    audioManager.cleanup();
    if (skyVAO) glDeleteVertexArrays(1, &skyVAO);
}
