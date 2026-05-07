// ============================================================
//  text_renderer.h — FreeType-based OpenGL Text Rendering
// ============================================================
#ifndef TEXT_RENDERER_H
#define TEXT_RENDERER_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <map>

class Shader;

// Per-character glyph data loaded from FreeType
struct Character {
    GLuint     textureID;  // Glyph texture handle
    glm::ivec2 size;       // Width, height of glyph bitmap
    glm::ivec2 bearing;    // Offset from baseline to top-left
    unsigned   advance;    // Horizontal advance to next character (in 1/64 pixels)
};

class TextRenderer
{
public:
    std::map<char, Character> characters;
    GLuint VAO = 0, VBO = 0;
    bool initialized = false;

    // Load a font file and rasterize ASCII glyphs into textures
    void init(const std::string& fontPath, int fontSize);

    // Render a string at (x, y) screen coordinates with given scale and color
    void renderText(Shader& shader, const std::string& text,
                    float x, float y, float scale, const glm::vec3& color);

    // Measure text width in pixels (for centering)
    float measureWidth(const std::string& text, float scale) const;

    void cleanup();
};

#endif // TEXT_RENDERER_H
