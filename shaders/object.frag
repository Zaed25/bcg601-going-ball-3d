// ============================================================
// Object Fragment Shader — Phong Lighting Model
// Computes ambient + diffuse + specular lighting per-fragment
// using a single directional light source.
// ============================================================
#version 330 core

out vec4 FragColor;

in vec3 FragPos;    // Interpolated world-space position
in vec3 Normal;     // Interpolated world-space normal

// Material / object color (set per draw call)
uniform vec3 objectColor;

// Directional light parameters
uniform vec3 lightDir;      // Direction TO the light (normalized)
uniform vec3 lightColor;    // Light color (usually white)

// Camera position for specular highlights
uniform vec3 viewPos;

void main()
{
    // ── Ambient ─────────────────────────────────────────────
    // Constant base illumination so nothing is pure black
    float ambientStrength = 0.35;
    vec3 ambient = ambientStrength * lightColor;

    // ── Diffuse ─────────────────────────────────────────────
    // Lambertian reflectance: intensity ∝ cos(angle between normal and light)
    vec3 norm = normalize(Normal);
    vec3 dir  = normalize(lightDir);
    float diff = max(dot(norm, dir), 0.0);
    vec3 diffuse = diff * lightColor;

    // ── Specular (Blinn-Phong) ──────────────────────────────
    // Shiny highlight using the half-vector between view and light directions
    float specularStrength = 0.5;
    vec3 viewDir  = normalize(viewPos - FragPos);
    vec3 halfDir  = normalize(dir + viewDir);
    float spec    = pow(max(dot(norm, halfDir), 0.0), 64.0);
    vec3 specular = specularStrength * spec * lightColor;

    // ── Final color ─────────────────────────────────────────
    vec3 result = (ambient + diffuse + specular) * objectColor;
    FragColor = vec4(result, 1.0);
}
