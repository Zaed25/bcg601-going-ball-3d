// ============================================================
//  text_renderer.cpp — FreeType Text Rendering Implementation
// ============================================================
//  Pipeline: FreeType rasterizes each ASCII character into an
//  8-bit grayscale bitmap → uploaded to an OpenGL texture →
//  rendered as a textured quad using an orthographic projection.
//  We use GL_RED format and a shader that maps red → alpha.
// ============================================================
#include "text_renderer.h"
#include "shader.h"

#include <glm/gtc/matrix_transform.hpp>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <iostream>

// ============================================================
//  Initialize FreeType, load font, and create glyph textures
// ============================================================
void TextRenderer::init(const std::string& fontPath, int fontSize)
{
    FT_Library ft;
    if (FT_Init_FreeType(&ft)) {
        std::cerr << "[TextRenderer] ERROR: Could not init FreeType\n";
        return;
    }

    FT_Face face;
    if (FT_New_Face(ft, fontPath.c_str(), 0, &face)) {
        std::cerr << "[TextRenderer] ERROR: Failed to load font: " << fontPath << "\n";
        FT_Done_FreeType(ft);
        return;
    }

    // Set pixel size (width=0 means auto-calculate from height)
    FT_Set_Pixel_Sizes(face, 0, fontSize);

    // Disable byte-alignment restriction (glyph bitmaps are 1-byte aligned)
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // ── Load first 128 ASCII characters ─────────────────────
    for (unsigned char c = 0; c < 128; ++c) {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
            std::cerr << "[TextRenderer] WARNING: Failed to load glyph '" << c << "'\n";
            continue;
        }

        // Create texture from the glyph bitmap
        GLuint texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RED,
            face->glyph->bitmap.width,
            face->glyph->bitmap.rows,
            0, GL_RED, GL_UNSIGNED_BYTE,
            face->glyph->bitmap.buffer
        );

        // Clamp to edge to prevent artifacts
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        Character ch = {
            texture,
            glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            (unsigned)face->glyph->advance.x
        };
        characters[c] = ch;
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // ── Create VAO/VBO for text quads ───────────────────────
    // Each character is a quad = 6 vertices × 4 floats (x, y, u, v)
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // Allocate enough for one quad; updated per-character via glBufferSubData
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    initialized = true;
    std::cout << "[TextRenderer] Loaded " << characters.size() << " glyphs from " << fontPath << "\n";
}

// ============================================================
//  Render a string of text at screen coordinates
// ============================================================
void TextRenderer::renderText(Shader& shader, const std::string& text,
                              float x, float y, float scale, const glm::vec3& color)
{
    if (!initialized) return;

    shader.use();
    shader.setVec3("textColor", color);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAO);

    for (char c : text) {
        auto it = characters.find(c);
        if (it == characters.end()) continue;

        const Character& ch = it->second;

        // Calculate quad position using glyph metrics
        //   bearing.x = horizontal offset from cursor to left edge
        //   bearing.y = vertical offset from baseline to top edge
        float xpos = x + ch.bearing.x * scale;
        float ypos = y - (ch.size.y - ch.bearing.y) * scale;

        float w = ch.size.x * scale;
        float h = ch.size.y * scale;

        // 6 vertices for two triangles forming a quad
        float vertices[6][4] = {
            { xpos,     ypos + h,  0.0f, 0.0f },
            { xpos,     ypos,      0.0f, 1.0f },
            { xpos + w, ypos,      1.0f, 1.0f },

            { xpos,     ypos + h,  0.0f, 0.0f },
            { xpos + w, ypos,      1.0f, 1.0f },
            { xpos + w, ypos + h,  1.0f, 0.0f },
        };

        // Bind glyph texture and update quad VBO
        glBindTexture(GL_TEXTURE_2D, ch.textureID);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        glDrawArrays(GL_TRIANGLES, 0, 6);

        // Advance cursor (advance is in 1/64 pixels)
        x += (ch.advance >> 6) * scale;
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// ============================================================
//  Measure text width in pixels (for centering text on screen)
// ============================================================
float TextRenderer::measureWidth(const std::string& text, float scale) const
{
    float width = 0.0f;
    for (char c : text) {
        auto it = characters.find(c);
        if (it != characters.end()) {
            width += (it->second.advance >> 6) * scale;
        }
    }
    return width;
}

// ============================================================
//  Cleanup
// ============================================================
void TextRenderer::cleanup()
{
    for (auto& [c, ch] : characters) {
        glDeleteTextures(1, &ch.textureID);
    }
    characters.clear();
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    VAO = VBO = 0;
    initialized = false;
}
