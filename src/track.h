// ============================================================
//  track.h — Track, Obstacles & Collectibles
// ============================================================
//  The track is composed of rectangular segments placed along
//  the +Z axis. Obstacles (red cubes) and collectibles (gold
//  coins) are spawned on segments. This file defines all three
//  entity types and the procedural generation logic.
// ============================================================
#ifndef TRACK_H
#define TRACK_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

class Shader;

// ── Obstacle (static red cube on the track) ─────────────────
struct Obstacle
{
    glm::vec3 position;                    // World center
    glm::vec3 halfExtents{0.6f, 0.6f, 0.6f};  // Half-size for AABB
};

// ── Collectible (rotating gold coin) ────────────────────────
struct Collectible
{
    glm::vec3 position;           // World center
    float     radius = 0.4f;     // Bounding sphere radius
    bool      collected = false;  // Already picked up?
};

// ── Single track segment (rectangular platform) ─────────────
struct TrackSegment
{
    glm::vec3 position;           // World center of the slab
    float width  = 6.0f;         // X extent (full width)
    float length = 20.0f;        // Z extent (full length)
    float height = 1.0f;         // Y extent (slab thickness)

    std::vector<Obstacle>    obstacles;
    std::vector<Collectible> collectibles;

    // Get the top surface Y coordinate
    float topY() const { return position.y + height * 0.5f; }

    // Check if an XZ point is within this segment's bounds
    bool containsXZ(float x, float z) const
    {
        return x >= position.x - width  * 0.5f &&
               x <= position.x + width  * 0.5f &&
               z >= position.z - length * 0.5f &&
               z <= position.z + length * 0.5f;
    }
};

// ── Track manager ───────────────────────────────────────────
class Track
{
public:
    std::vector<TrackSegment> segments;

    // Shared cube mesh (used for segments + obstacles)
    GLuint cubeVAO = 0, cubeVBO = 0;

    // Shared sphere mesh (used for collectibles)
    GLuint coinVAO = 0, coinVBO = 0, coinEBO = 0;
    int coinIndexCount = 0;

    void init();
    void generate(int numSegments = 30);
    void updateStreaming(float playerZ);
    void render(Shader& shader, float time);
    void cleanup();

    // Find segment index at the given XZ position, or -1 if none
    int getSegmentAt(float x, float z) const;

private:
    float nextSegmentZ = 0.0f;   // Start Z for the next generated segment
    float currentTrackX = 0.0f;  // Running lateral offset used for track curves
    int generatedCount = 0;      // Total number of generated segments so far

    void appendSegment();
    void trimOldSegments(float playerZ);
    void createCubeMesh();
    void createCoinMesh();
};

#endif // TRACK_H
