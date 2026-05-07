// ============================================================
// Text Vertex Shader — 2D Orthographic Overlay
// Used for rendering FreeType glyph quads on screen.
// Each vertex carries (x, y) position and (s, t) tex-coords
// packed into a single vec4.
// ============================================================
#version 330 core

layout (location = 0) in vec4 vertex;   // <x, y, texU, texV>

out vec2 TexCoords;

uniform mat4 projection;   // Orthographic projection (screen pixels)

void main()
{
    gl_Position = projection * vec4(vertex.xy, 0.0, 1.0);
    TexCoords   = vertex.zw;
}
