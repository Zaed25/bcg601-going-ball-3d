// ============================================================
//  track.cpp — Track, Obstacles & Collectibles Implementation
// ============================================================
#include "track.h"
#include "shader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cstdlib>
#include <cmath>
#include <ctime>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ============================================================
//  Cube Mesh Generation (unit cube centered at origin)
// ============================================================
//  36 vertices (6 faces × 2 triangles × 3 verts), each with
//  position (3) + normal (3) = 6 floats per vertex.
//  Keep every face wound counter-clockwise because the game
//  enables back-face culling in the main render path.
static const float CUBE_VERTICES[] = {
    // positions           // normals
    // Back face (−Z)
    -0.5f, -0.5f, -0.5f,  0, 0,-1,  -0.5f,  0.5f, -0.5f,  0, 0,-1,   0.5f,  0.5f, -0.5f,  0, 0,-1,
     0.5f,  0.5f, -0.5f,  0, 0,-1,   0.5f, -0.5f, -0.5f,  0, 0,-1,  -0.5f, -0.5f, -0.5f,  0, 0,-1,
    // Front face (+Z)
    -0.5f, -0.5f,  0.5f,  0, 0, 1,   0.5f, -0.5f,  0.5f,  0, 0, 1,   0.5f,  0.5f,  0.5f,  0, 0, 1,
     0.5f,  0.5f,  0.5f,  0, 0, 1,  -0.5f,  0.5f,  0.5f,  0, 0, 1,  -0.5f, -0.5f,  0.5f,  0, 0, 1,
    // Left face (−X)
    -0.5f,  0.5f,  0.5f, -1, 0, 0,  -0.5f,  0.5f, -0.5f, -1, 0, 0,  -0.5f, -0.5f, -0.5f, -1, 0, 0,
    -0.5f, -0.5f, -0.5f, -1, 0, 0,  -0.5f, -0.5f,  0.5f, -1, 0, 0,  -0.5f,  0.5f,  0.5f, -1, 0, 0,
    // Right face (+X)
     0.5f,  0.5f,  0.5f,  1, 0, 0,   0.5f, -0.5f, -0.5f,  1, 0, 0,   0.5f,  0.5f, -0.5f,  1, 0, 0,
     0.5f, -0.5f, -0.5f,  1, 0, 0,   0.5f,  0.5f,  0.5f,  1, 0, 0,   0.5f, -0.5f,  0.5f,  1, 0, 0,
    // Bottom face (−Y)
    -0.5f, -0.5f, -0.5f,  0,-1, 0,   0.5f, -0.5f, -0.5f,  0,-1, 0,   0.5f, -0.5f,  0.5f,  0,-1, 0,
     0.5f, -0.5f,  0.5f,  0,-1, 0,  -0.5f, -0.5f,  0.5f,  0,-1, 0,  -0.5f, -0.5f, -0.5f,  0,-1, 0,
    // Top face (+Y)
    -0.5f,  0.5f, -0.5f,  0, 1, 0,   0.5f,  0.5f,  0.5f,  0, 1, 0,   0.5f,  0.5f, -0.5f,  0, 1, 0,
     0.5f,  0.5f,  0.5f,  0, 1, 0,  -0.5f,  0.5f, -0.5f,  0, 1, 0,  -0.5f,  0.5f,  0.5f,  0, 1, 0,
};

void Track::createCubeMesh()
{
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);

    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(CUBE_VERTICES), CUBE_VERTICES, GL_STATIC_DRAW);

    // Position (location 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Normal (location 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

// ============================================================
//  Coin Mesh — small sphere for collectibles
// ============================================================
void Track::createCoinMesh()
{
    std::vector<float>    verts;
    std::vector<unsigned> idxs;

    int sectors = 16, stacks = 8;
    float r = 0.4f;
    float sectorStep = 2.0f * (float)M_PI / sectors;
    float stackStep  = (float)M_PI / stacks;

    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = (float)M_PI / 2.0f - i * stackStep;
        float xy = cosf(stackAngle);
        float z  = sinf(stackAngle);
        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * sectorStep;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            verts.push_back(x * r);
            verts.push_back(z * r);
            verts.push_back(y * r);
            verts.push_back(x);
            verts.push_back(z);
            verts.push_back(y);
        }
    }

    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;
        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) { idxs.push_back(k1); idxs.push_back(k2); idxs.push_back(k1+1); }
            if (i != stacks-1) { idxs.push_back(k1+1); idxs.push_back(k2); idxs.push_back(k2+1); }
        }
    }

    coinIndexCount = (int)idxs.size();

    glGenVertexArrays(1, &coinVAO);
    glGenBuffers(1, &coinVBO);
    glGenBuffers(1, &coinEBO);

    glBindVertexArray(coinVAO);
    glBindBuffer(GL_ARRAY_BUFFER, coinVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, coinEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idxs.size() * sizeof(unsigned), idxs.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

// ============================================================
//  Initialize — create meshes
// ============================================================
void Track::init()
{
    createCubeMesh();
    createCoinMesh();
    srand((unsigned)time(nullptr));
}

// ============================================================
//  Procedural Track Generation
// ============================================================
//  Creates a sequence of rectangular platforms along +Z.
//  Some segments are offset in X (slight curves).
//  Gaps appear between some segments (fall zones).
//  Obstacles and collectibles are placed randomly.
void Track::generate(int numSegments)
{
    segments.clear();
    nextSegmentZ = 0.0f;
    currentTrackX = 0.0f;
    generatedCount = 0;

    for (int i = 0; i < numSegments; ++i) {
        appendSegment();
    }
}

void Track::appendSegment()
{
    TrackSegment seg;
    seg.width  = 6.0f;
    seg.length = 20.0f;
    seg.height = 1.0f;

    // ── Slight lateral curves after first few segments ──────
    // Keep offsets small (±1 per step, max ±4) so the track stays
    // mostly forward-scrolling and items remain visible.
    if (generatedCount > 3 && rand() % 4 == 0) {
        float shift = ((rand() % 3) - 1) * 1.0f;   // −1, 0, or +1
        currentTrackX += shift;
        if (currentTrackX >  4.0f) currentTrackX =  4.0f;
        if (currentTrackX < -4.0f) currentTrackX = -4.0f;
    }

    seg.position = glm::vec3(currentTrackX, 0.0f, nextSegmentZ + seg.length * 0.5f);

    // ── Place obstacles (red cubes) on some segments ────────
    if (generatedCount > 1 && rand() % 2 == 0) {
        Obstacle obs;
        // Place on left, center, or right third of the track
        float laneOffset = ((rand() % 3) - 1) * 1.8f;
        obs.position = glm::vec3(
            currentTrackX + laneOffset,
            seg.position.y + seg.height * 0.5f + 0.8f,
            seg.position.z + ((rand() % 10) - 5) * 1.0f
        );
        obs.halfExtents = glm::vec3(0.8f, 0.8f, 0.8f);
        seg.obstacles.push_back(obs);

        // Sometimes add a second obstacle to narrow the passage
        if (rand() % 3 == 0) {
            Obstacle obs2;
            float lane2 = laneOffset > 0 ? laneOffset - 3.6f : laneOffset + 3.6f;
            obs2.position = glm::vec3(
                currentTrackX + lane2,
                seg.position.y + seg.height * 0.5f + 0.8f,
                obs.position.z
            );
            obs2.halfExtents = glm::vec3(0.8f, 0.8f, 0.8f);
            seg.obstacles.push_back(obs2);
        }
    }

    // ── Place collectibles (coins) on most segments ─────────
    if (generatedCount > 0 && rand() % 3 != 0) {
        int numCoins = 2 + rand() % 3;
        for (int c = 0; c < numCoins; ++c) {
            Collectible col;
            col.position = glm::vec3(
                currentTrackX + ((rand() % 5) - 2) * 0.8f,
                seg.position.y + seg.height * 0.5f + 1.2f,
                seg.position.z + ((rand() % 14) - 7) * 1.0f
            );
            col.radius = 0.5f;
            col.collected = false;
            seg.collectibles.push_back(col);
        }
    }

    segments.push_back(seg);
    ++generatedCount;

    // ── Gap between segments (fall zone) ────────────────────
    float gap = 0.0f;
    if (generatedCount > 3 && rand() % 5 == 0) {
        gap = 2.5f + (rand() % 3);
    }
    nextSegmentZ += seg.length + gap;
}

void Track::trimOldSegments(float playerZ)
{
    const float keepBehindDistance = 35.0f;
    while (!segments.empty()) {
        const TrackSegment& front = segments.front();
        float backEdge = front.position.z + front.length * 0.5f;
        if (backEdge >= playerZ - keepBehindDistance) break;
        segments.erase(segments.begin());
    }
}

void Track::updateStreaming(float playerZ)
{
    const float generateAheadDistance = 180.0f;
    while (segments.empty() ||
           segments.back().position.z + segments.back().length * 0.5f < playerZ + generateAheadDistance) {
        appendSegment();
    }

    trimOldSegments(playerZ);
}

// ============================================================
//  Find which segment the given XZ position is over
// ============================================================
//  Returns the segment index, or -1 if the position is over
//  a gap (no segment beneath). This is the core of the
//  "fall off track" collision detection.
int Track::getSegmentAt(float x, float z) const
{
    for (int i = 0; i < (int)segments.size(); ++i) {
        if (segments[i].containsXZ(x, z)) return i;
    }
    return -1;   // Over a gap → ball should fall
}

// ============================================================
//  Render all track segments, obstacles, and collectibles
// ============================================================
void Track::render(Shader& shader, float time)
{
    shader.use();

    // ── Render track segments (gray slabs) ──────────────────
    for (auto& seg : segments) {
        glm::mat4 model(1.0f);
        model = glm::translate(model, seg.position);
        model = glm::scale(model, glm::vec3(seg.width, seg.height, seg.length));

        shader.setMat4("model", model);
        shader.setVec3("objectColor", glm::vec3(0.35f, 0.35f, 0.40f));  // Dark gray

        glBindVertexArray(cubeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // ── Render obstacles (red cubes) ────────────────────
        for (auto& obs : seg.obstacles) {
            glm::mat4 om(1.0f);
            om = glm::translate(om, obs.position);
            om = glm::scale(om, obs.halfExtents * 2.0f);

            shader.setMat4("model", om);
            shader.setVec3("objectColor", glm::vec3(0.85f, 0.15f, 0.15f));  // Red

            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
        glBindVertexArray(0);

        // ── Render collectibles (gold coins) ────────────────
        for (auto& col : seg.collectibles) {
            if (col.collected) continue;

            glm::mat4 cm(1.0f);
            cm = glm::translate(cm, col.position);
            // Floating bob animation (sine wave on Y)
            cm = glm::translate(cm, glm::vec3(0.0f, sinf(time * 2.5f + col.position.z) * 0.3f, 0.0f));
            // Spinning rotation around Y-axis
            cm = glm::rotate(cm, time * 2.0f, glm::vec3(0.0f, 1.0f, 0.0f));
            // Flatten into a coin shape
            cm = glm::scale(cm, glm::vec3(1.0f, 0.3f, 1.0f));

            shader.setMat4("model", cm);
            shader.setVec3("objectColor", glm::vec3(1.0f, 0.84f, 0.0f));  // Gold

            glBindVertexArray(coinVAO);
            glDrawElements(GL_TRIANGLES, coinIndexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }
    }
}

// ============================================================
//  Cleanup GPU resources
// ============================================================
void Track::cleanup()
{
    if (cubeVAO) glDeleteVertexArrays(1, &cubeVAO);
    if (cubeVBO) glDeleteBuffers(1, &cubeVBO);
    if (coinVAO) glDeleteVertexArrays(1, &coinVAO);
    if (coinVBO) glDeleteBuffers(1, &coinVBO);
    if (coinEBO) glDeleteBuffers(1, &coinEBO);
    cubeVAO = cubeVBO = coinVAO = coinVBO = coinEBO = 0;
}
