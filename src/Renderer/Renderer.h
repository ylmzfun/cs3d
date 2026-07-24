#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <string>

// ============================================================
// Math / Collision
// ============================================================
struct AABB {
    glm::vec3 min;
    glm::vec3 max;
};

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;
    bool intersects(const AABB& aabb, float* distance = nullptr) const;
};

// ============================================================
// Material system — simulates real-world surfaces
// ============================================================
struct Material {
    glm::vec3 ambient   = {0.2f, 0.2f, 0.2f};   // ambient reflectance
    glm::vec3 diffuse   = {0.8f, 0.8f, 0.8f};   // diffuse color
    glm::vec3 specular  = {0.0f, 0.0f, 0.0f};   // specular highlight
    float shininess     = 0.0f;                   // 0–128

    Material() = default;
    Material(const glm::vec3& amb, const glm::vec3& dif,
             const glm::vec3& spec = glm::vec3(0), float shin = 0)
        : ambient(amb), diffuse(dif), specular(spec), shininess(shin) {}

    void apply() const;   // calls glMaterialfv
};

// Simple fallback when lighting is off
struct Color {
    float r, g, b, a = 1.0f;
    Color() : r(1), g(1), b(1), a(1) {}
    Color(float r_, float g_, float b_, float a_ = 1.0f) : r(r_), g(g_), b(b_), a(a_) {}
};

// ============================================================
// Predefined realistic materials
// ============================================================
namespace Materials {
    // Walls & architecture
    inline Material Concrete()   { return {{0.15f,0.14f,0.13f}, {0.55f,0.52f,0.48f}, {0.1f,0.1f,0.1f}, 2.0f}; }
    inline Material Brick()      { return {{0.12f,0.08f,0.05f}, {0.65f,0.35f,0.20f}, {0.05f,0.03f,0.02f}, 1.0f}; }
    inline Material Plaster()    { return {{0.20f,0.18f,0.15f}, {0.85f,0.78f,0.65f}, {0.08f,0.07f,0.06f}, 2.0f}; }
    inline Material DarkMetal()  { return {{0.05f,0.05f,0.06f}, {0.25f,0.25f,0.28f}, {0.50f,0.50f,0.55f}, 64.0f}; }
    inline Material Wood()       { return {{0.08f,0.05f,0.02f}, {0.55f,0.35f,0.15f}, {0.05f,0.03f,0.02f}, 1.0f}; }
    inline Material Crate()      { return {{0.10f,0.07f,0.04f}, {0.70f,0.50f,0.25f}, {0.05f,0.03f,0.02f}, 1.0f}; }

    // Floor & ground
    inline Material ConcreteFloor() { return {{0.10f,0.10f,0.11f}, {0.40f,0.40f,0.42f}, {0.05f,0.05f,0.05f}, 1.0f}; }
    inline Material TileFloor()     { return {{0.08f,0.08f,0.08f}, {0.60f,0.55f,0.48f}, {0.15f,0.15f,0.15f}, 8.0f}; }

    // Characters
    inline Material Skin()       { return {{0.15f,0.10f,0.07f}, {0.70f,0.50f,0.35f}, {0.10f,0.06f,0.04f}, 2.0f}; }
    inline Material DarkFabric() { return {{0.03f,0.03f,0.04f}, {0.15f,0.15f,0.18f}, {0.01f,0.01f,0.01f}, 0.5f}; }
    inline Material RedFabric()  { return {{0.10f,0.02f,0.02f}, {0.65f,0.12f,0.10f}, {0.02f,0.01f,0.01f}, 1.0f}; }
    inline Material Boots()      { return {{0.02f,0.02f,0.02f}, {0.10f,0.08f,0.07f}, {0.05f,0.05f,0.05f}, 4.0f}; }

    // Props
    inline Material Barrel()     { return {{0.06f,0.05f,0.04f}, {0.30f,0.25f,0.18f}, {0.30f,0.28f,0.25f}, 16.0f}; }
    inline Material Rust()       { return {{0.08f,0.04f,0.02f}, {0.50f,0.25f,0.10f}, {0.05f,0.03f,0.02f}, 1.0f}; }
}
