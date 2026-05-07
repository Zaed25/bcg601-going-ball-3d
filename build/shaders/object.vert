// ============================================================
// Object Vertex Shader — Phong Lighting Model
// Transforms vertices to world-space and passes interpolated
// normals + fragment positions to the fragment shader.
// ============================================================
#version 330 core

layout (location = 0) in vec3 aPos;     // Vertex position (model-space)
layout (location = 1) in vec3 aNormal;  // Vertex normal   (model-space)

out vec3 FragPos;   // World-space fragment position
out vec3 Normal;    // World-space normal (corrected for non-uniform scale)

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    // Transform position to world-space for lighting calculations
    FragPos = vec3(model * vec4(aPos, 1.0));

    // Use the normal matrix (transpose of inverse of model) to correctly
    // transform normals when the model has non-uniform scaling
    Normal = mat3(transpose(inverse(model))) * aNormal;

    // Final clip-space position for rasterization
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
