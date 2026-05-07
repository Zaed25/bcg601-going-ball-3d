// ============================================================
// Text Fragment Shader — Glyph Alpha Rendering
// Samples the red channel of a FreeType glyph texture and uses
// it as the alpha component, allowing colored text on any bg.
// ============================================================
#version 330 core

in vec2 TexCoords;
out vec4 color;

uniform sampler2D text;       // Glyph texture (single-channel / red)
uniform vec3 textColor;       // Desired text color

void main()
{
    // FreeType renders glyphs into a single-channel (red) bitmap.
    // We use that value as our alpha for transparency.
    float alpha = texture(text, TexCoords).r;
    color = vec4(textColor, alpha);
}
