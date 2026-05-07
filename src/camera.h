// ============================================================
//  camera.h — Third-Person Follow Camera
// ============================================================
//  Smoothly follows the ball from behind and above.
//  Provides the view matrix for the rendering pipeline.
// ============================================================
#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera
{
public:
    glm::vec3 position{0.0f, 8.0f, -12.0f};  // Current camera position
    glm::vec3 target{0.0f};                    // Look-at target

    // Offset from the ball (behind and above)
    float heightOffset   = 8.0f;
    float distanceBehind = 12.0f;

    // Smoothing factor for camera follow (0 = instant, 1 = no movement)
    float smoothing = 0.08f;

    // ── Update camera to follow a target position ───────────
    // Uses linear interpolation (lerp) for smooth following.
    // ballPos: current world position of the ball
    // ballForwardZ: the Z direction the ball moves (+Z = forward)
    void follow(const glm::vec3& ballPos, float /*dt*/)
    {
        // Desired camera position: behind and above the ball
        glm::vec3 desiredPos = ballPos + glm::vec3(0.0f, heightOffset, -distanceBehind);
        glm::vec3 desiredTarget = ballPos + glm::vec3(0.0f, 0.0f, 5.0f);  // Look slightly ahead

        // Smooth interpolation toward desired position
        position = glm::mix(position, desiredPos, smoothing);
        target   = glm::mix(target, desiredTarget, smoothing);
    }

    // ── Get the view matrix for rendering ───────────────────
    glm::mat4 getViewMatrix() const
    {
        return glm::lookAt(position, target, glm::vec3(0.0f, 1.0f, 0.0f));
    }
};

#endif // CAMERA_H
