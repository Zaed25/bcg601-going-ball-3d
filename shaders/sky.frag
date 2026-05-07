// ============================================================
// Sky Fragment Shader — Vertical Gradient
// Creates a smooth gradient from bottom color to top color,
// giving a simple but effective sky backdrop without textures.
// ============================================================
#version 330 core

in vec2 TexCoords;
out vec4 FragColor;

void main()
{
    // Deep dark blue at the top, warm purple-pink horizon at bottom
    vec3 topColor    = vec3(0.05, 0.05, 0.20);   // Dark navy
    vec3 bottomColor = vec3(0.45, 0.20, 0.55);   // Soft purple
    vec3 color = mix(bottomColor, topColor, TexCoords.y);
    FragColor = vec4(color, 1.0);
}
