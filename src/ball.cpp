// ============================================================
//  ball.cpp — Ball Entity Implementation
// ============================================================
#include "ball.h"
#include "shader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ── Generate a UV-sphere mesh ───────────────────────────────
// Creates vertices with positions and normals using spherical
// coordinates. For a unit sphere, the normal at each vertex
// equals its position vector (pointing outward from center).
//
// Parameters:
//   sectors — number of longitude slices (horizontal)
//   stacks  — number of latitude  slices (vertical)
void Ball::generateSphere(int sectors, int stacks)
{
    std::vector<float>    vertices;
    std::vector<unsigned> indices;

    float sectorStep = 2.0f * (float)M_PI / sectors;
    float stackStep  = (float)M_PI / stacks;

    // ── Vertex generation ───────────────────────────────────
    // Iterate latitude (top-to-bottom) then longitude (around)
    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = (float)M_PI / 2.0f - i * stackStep;   // π/2 → -π/2
        float xy = cosf(stackAngle);
        float z  = sinf(stackAngle);

        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * sectorStep;   // 0 → 2π

            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);

            // Position (scaled by radius)
            vertices.push_back(x * radius);
            vertices.push_back(z * radius);   // z becomes y (up)
            vertices.push_back(y * radius);

            // Normal (unit sphere: normal = normalized position)
            vertices.push_back(x);
            vertices.push_back(z);
            vertices.push_back(y);
        }
    }

    // ── Index generation ────────────────────────────────────
    // Connect adjacent vertices with two triangles per quad
    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;

        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            if (i != stacks - 1) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }

    indexCount = (int)indices.size();

    // ── Upload to GPU ───────────────────────────────────────
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned),
                 indices.data(), GL_STATIC_DRAW);

    // Position attribute (location = 0): 3 floats, stride = 6 floats
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal attribute (location = 1): 3 floats, offset = 3 floats
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

// ── Initialize the ball ─────────────────────────────────────
void Ball::init()
{
    generateSphere(32, 16);   // 32 longitude × 16 latitude slices
    reset();
}

// ── Launch a jump from the current segment ──────────────────
void Ball::jump()
{
    if (!isAlive || isAirborne()) return;

    isJumping = true;
    isFalling = false;
    velocity.y = jumpSpeed;
}

// ── Begin dropping after leaving the track ──────────────────
void Ball::startFalling()
{
    if (!isAlive || isFalling) return;

    isJumping = false;
    isFalling = true;
    if (velocity.y > 0.0f) velocity.y = 0.0f;
}

// ── Snap back onto a segment surface ────────────────────────
void Ball::land(float surfaceY)
{
    position.y = surfaceY;
    velocity.y = 0.0f;
    isJumping = false;
    isFalling = false;
}

// ── Update ball position each frame ─────────────────────────
// leftRight: -1.0 (left), 0.0 (center), +1.0 (right) from input
void Ball::update(float dt, float leftRight)
{
    if (!isAlive) return;

    // Horizontal motion continues both on the track and while airborne.
    // This lets the player steer during a jump and carry momentum across gaps.
    velocity.x = -leftRight * lateralSpeed;
    velocity.z = forwardSpeed;

    if (isAirborne()) {
        velocity.y -= gravity * dt;
    } else {
        velocity.y = 0.0f;
    }

    position += velocity * dt;

    // Roll based on horizontal travel so sideways steering also feels physical.
    float horizontalDistance = glm::length(glm::vec2(velocity.x, velocity.z)) * dt;
    rotationAngle += horizontalDistance / radius * (180.0f / (float)M_PI);

    if (position.y < -15.0f) {
        isAlive = false;
    }
}

// ── Render the ball ─────────────────────────────────────────
void Ball::render(Shader& shader)
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);

    // Rolling rotation around the X-axis (ball rolls forward)
    model = glm::rotate(model, glm::radians(-rotationAngle), glm::vec3(1.0f, 0.0f, 0.0f));

    shader.use();
    shader.setMat4("model", model);
    shader.setVec3("objectColor", glm::vec3(0.1f, 0.6f, 0.9f));   // Teal blue

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// ── Reset ball to starting state ────────────────────────────
void Ball::reset()
{
    position = glm::vec3(0.0f, 1.5f, 2.0f);
    velocity = glm::vec3(0.0f);
    rotationAngle = 0.0f;
    isJumping = false;
    isFalling = false;
    isAlive   = true;
}

// ── Cleanup GPU resources ───────────────────────────────────
void Ball::cleanup()
{
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
    VAO = VBO = EBO = 0;
}
