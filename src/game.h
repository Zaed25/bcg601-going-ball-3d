// ============================================================
//  game.h — Game State Machine & Orchestrator
// ============================================================
//  Manages the complete game lifecycle:
//    MENU → PLAYING → GAME_OVER → (restart) → PLAYING
//  Owns all subsystems and coordinates input, update, render.
// ============================================================
#ifndef GAME_H
#define GAME_H

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "shader.h"
#include "camera.h"
#include "ball.h"
#include "track.h"
#include "text_renderer.h"
#include "audio_manager.h"

// ── Game states ─────────────────────────────────────────────
enum class GameState {
    MENU,       // Start screen — waiting for player to press ENTER
    PLAYING,    // Active gameplay
    GAME_OVER   // Lost — show score, wait for R to restart
};

class Game
{
public:
    // ── Window reference ────────────────────────────────────
    GLFWwindow* window = nullptr;
    int screenWidth  = 1280;
    int screenHeight = 720;

    // ── Game state ──────────────────────────────────────────
    GameState state = GameState::MENU;
    int score = 0;
    float gameTime = 0.0f;   // Elapsed time since game start (for animations)

    // ── Subsystems ──────────────────────────────────────────
    Shader objectShader;
    Shader textShader;
    Shader skyShader;

    Camera camera;
    Ball   ball;
    Track  track;
    TextRenderer textRenderer;
    AudioManager audioManager;

    // ── Sky background VAO (empty — uses gl_VertexID) ───────
    GLuint skyVAO = 0;

    // ── Public interface ────────────────────────────────────
    void init(GLFWwindow* win, int width, int height);
    void processInput(float dt);
    void update(float dt);
    void render();
    void cleanup();

private:
    bool jumpKeyWasDown = false;

    void resetGame();
    void checkCollisions();
    void renderScene();
    void renderUI();
    void renderSky();
};

#endif // GAME_H
