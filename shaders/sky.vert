// ============================================================
// Sky Vertex Shader — Fullscreen Gradient Background
// Renders a fullscreen triangle that covers the entire viewport.
// The large triangle is clipped to the screen rectangle by the
// hardware, which is more efficient than a quad (1 draw call).
// ============================================================
#version 330 core

out vec2 TexCoords;

void main()
{
    // Generate a fullscreen triangle using vertex ID (no VBO needed):
    //   ID 0 → (-1, -1)    ID 1 → (3, -1)    ID 2 → (-1, 3)
    // This oversized triangle covers the entire [-1,1] clip space.
    float x = float((gl_VertexID & 1) * 4 - 1);
    float y = float((gl_VertexID & 2) * 2 - 1);
    TexCoords = vec2(x * 0.5 + 0.5, y * 0.5 + 0.5);
    gl_Position = vec4(x, y, 0.9999, 1.0);   // Near the far plane
}
