// ============================================================
//  ball.h — Ball Entity (Player Character)
// ============================================================
//  Manages the ball's position, velocity, rotation, and the
//  procedurally-generated UV-sphere mesh for rendering.
// ============================================================
#ifndef BALL_H
#define BALL_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

class Shader;

class Ball
{
public:
    // ── Physics state ───────────────────────────────────────
    glm::vec3 position{0.0f, 1.5f, 0.0f};   // World position (center)
    glm::vec3 velocity{0.0f};                 // Current velocity
    float radius      = 0.5f;                 // Bounding sphere radius
    float forwardSpeed = 12.0f;               // Constant forward speed
    float lateralSpeed = 8.0f;                // Left/right movement speed
    float jumpSpeed    = 9.5f;                // Upward launch speed for gap jumps
    float gravity      = 20.0f;               // Gravity acceleration
    float rotationAngle = 0.0f;               // Visual rolling rotation

    // ── State flags ─────────────────────────────────────────
    bool isJumping  = false;                  // True while the player is in a jump arc
    bool isFalling  = false;                  // True when the ball has no track under it
    bool isAlive    = true;                   // False after death condition

    // ── OpenGL handles ──────────────────────────────────────
    GLuint VAO = 0, VBO = 0, EBO = 0;
    int indexCount = 0;

    void init();
    void update(float dt, float leftRight);
    void jump();
    void startFalling();
    void land(float surfaceY);
    void render(Shader& shader);
    void reset();
    void cleanup();
    bool isAirborne() const { return isJumping || isFalling; }

private:
    void generateSphere(int sectors, int stacks);
};

#endif // BALL_H
