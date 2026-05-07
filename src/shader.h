// ============================================================
//  shader.h — OpenGL Shader Program Utility
// ============================================================
//  Loads vertex + fragment shader source from files, compiles
//  them, links into a program, and provides uniform setters.
//  This is a header-only utility for convenience.
// ============================================================
#ifndef SHADER_H
#define SHADER_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

class Shader
{
public:
    GLuint ID = 0;  // Program handle

    Shader() = default;

    // ── Construct from file paths ───────────────────────────
    Shader(const std::string& vertPath, const std::string& fragPath)
    {
        // 1. Read source code from disk
        std::string vertCode = readFile(vertPath);
        std::string fragCode = readFile(fragPath);
        if (vertCode.empty() || fragCode.empty()) return;

        // 2. Compile individual shaders
        GLuint vert = compile(vertCode.c_str(), GL_VERTEX_SHADER, vertPath);
        GLuint frag = compile(fragCode.c_str(), GL_FRAGMENT_SHADER, fragPath);

        // 3. Link into a program
        ID = glCreateProgram();
        glAttachShader(ID, vert);
        glAttachShader(ID, frag);
        glLinkProgram(ID);
        checkLink(ID);

        // Shaders are linked; individual objects no longer needed
        glDeleteShader(vert);
        glDeleteShader(frag);
    }

    // Activate this shader program
    void use() const { glUseProgram(ID); }

    // ── Uniform setters ─────────────────────────────────────
    void setBool (const std::string& n, bool  v) const { glUniform1i(loc(n), (int)v); }
    void setInt  (const std::string& n, int   v) const { glUniform1i(loc(n), v); }
    void setFloat(const std::string& n, float v) const { glUniform1f(loc(n), v); }
    void setVec3 (const std::string& n, const glm::vec3& v) const { glUniform3fv(loc(n), 1, glm::value_ptr(v)); }
    void setMat4 (const std::string& n, const glm::mat4& m) const { glUniformMatrix4fv(loc(n), 1, GL_FALSE, glm::value_ptr(m)); }

private:
    GLint loc(const std::string& name) const { return glGetUniformLocation(ID, name.c_str()); }

    // Read an entire file into a string
    static std::string readFile(const std::string& path)
    {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "[Shader] ERROR: Cannot open file: " << path << "\n";
            return "";
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    // Compile a single shader stage
    static GLuint compile(const char* src, GLenum type, const std::string& label)
    {
        GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);

        GLint ok;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetShaderInfoLog(s, sizeof(log), nullptr, log);
            std::cerr << "[Shader] COMPILE ERROR in " << label << ":\n" << log << "\n";
        }
        return s;
    }

    // Check program link status
    static void checkLink(GLuint prog)
    {
        GLint ok;
        glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
            std::cerr << "[Shader] LINK ERROR:\n" << log << "\n";
        }
    }
};

#endif // SHADER_H
