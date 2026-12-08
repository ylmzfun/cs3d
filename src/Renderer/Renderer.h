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

    // Slab test. distance = entry point (or exit if the origin is inside).
    bool intersects(const AABB& aabb, float* distance = nullptr) const;

    // Same test, also reports the outward normal of the entry face.
    bool intersectsFace(const AABB& aabb, float* distance, glm::vec3* normal) const;
};

// ============================================================
// Material system
// ============================================================
struct Material {
    glm::vec3 ambient   = {0.2f, 0.2f, 0.2f};
    glm::vec3 diffuse   = {0.8f, 0.8f, 0.8f};
    glm::vec3 specular  = {0.0f, 0.0f, 0.0f};
    float shininess     = 0.0f;
    unsigned int texture = 0;
    float textureScale = 0.35f;

    Material() = default;
    Material(const glm::vec3& amb, const glm::vec3& dif,
             const glm::vec3& spec = glm::vec3(0), float shin = 0)
        : ambient(amb), diffuse(dif), specular(spec), shininess(shin) {}

    void apply() const;
};

// Simple fallback when lighting is off
struct Color {
    float r, g, b, a = 1.0f;
    Color() : r(1), g(1), b(1), a(1) {}
    Color(float r_, float g_, float b_, float a_ = 1.0f) : r(r_), g(g_), b(b_), a(a_) {}
};

// ============================================================
// Dusty competitive-shooter palette
// ============================================================
namespace Materials {
    // Architecture
    inline Material Sandstone()      { return {{0.230f,0.200f,0.160f}, {0.640f,0.565f,0.440f}, {0.030f,0.030f,0.025f}, 3.0f}; }
    inline Material SandstoneLight() { return {{0.250f,0.225f,0.185f}, {0.710f,0.645f,0.520f}, {0.030f,0.030f,0.025f}, 3.0f}; }
    inline Material Plaster()        { return {{0.225f,0.210f,0.180f}, {0.680f,0.635f,0.545f}, {0.025f,0.025f,0.020f}, 2.0f}; }
    inline Material Concrete()       { return {{0.205f,0.205f,0.200f}, {0.545f,0.540f,0.520f}, {0.040f,0.040f,0.038f}, 8.0f}; }
    inline Material Brick()          { return {{0.170f,0.110f,0.080f}, {0.470f,0.300f,0.220f}, {0.030f,0.025f,0.020f}, 2.0f}; }
    inline Material DarkMetal()      { return {{0.055f,0.055f,0.060f}, {0.190f,0.195f,0.200f}, {0.380f,0.380f,0.400f}, 48.0f}; }
    inline Material Wood()           { return {{0.130f,0.085f,0.045f}, {0.420f,0.290f,0.165f}, {0.025f,0.020f,0.012f}, 3.0f}; }
    inline Material Crate()          { return {{0.160f,0.110f,0.060f}, {0.505f,0.380f,0.235f}, {0.025f,0.020f,0.012f}, 4.0f}; }
    inline Material CrateFrame()     { return {{0.095f,0.070f,0.040f}, {0.320f,0.225f,0.135f}, {0.020f,0.015f,0.010f}, 3.0f}; }
    inline Material Curb()           { return {{0.070f,0.068f,0.062f}, {0.210f,0.205f,0.190f}, {0.020f,0.020f,0.018f}, 2.0f}; }

    // Floors
    inline Material SandFloor()      { return {{0.230f,0.220f,0.195f}, {0.585f,0.550f,0.480f}, {0.020f,0.020f,0.018f}, 2.0f}; }
    inline Material SandFloorAlt()   { return {{0.215f,0.205f,0.185f}, {0.540f,0.505f,0.440f}, {0.018f,0.018f,0.016f}, 2.0f}; }
    inline Material ConcreteFloor()  { return {{0.190f,0.190f,0.185f}, {0.500f,0.495f,0.470f}, {0.030f,0.030f,0.028f}, 4.0f}; }

    // Characters — tan "T" side with dark tactical gear
    inline Material Skin()            { return {{0.240f,0.170f,0.120f}, {0.660f,0.480f,0.350f}, {0.050f,0.035f,0.025f}, 4.0f}; }
    inline Material TerroristShirt() { return {{0.240f,0.205f,0.150f}, {0.580f,0.500f,0.370f}, {0.015f,0.015f,0.010f}, 1.0f}; }
    inline Material TerroristShirtDark() { return {{0.185f,0.155f,0.115f}, {0.440f,0.380f,0.280f}, {0.012f,0.012f,0.010f}, 1.0f}; }
    inline Material TerroristPants() { return {{0.175f,0.160f,0.125f}, {0.420f,0.380f,0.300f}, {0.010f,0.010f,0.008f}, 1.0f}; }
    inline Material Vest()           { return {{0.120f,0.130f,0.105f}, {0.300f,0.320f,0.250f}, {0.020f,0.020f,0.018f}, 2.0f}; }
    inline Material Balaclava()      { return {{0.070f,0.070f,0.070f}, {0.180f,0.180f,0.180f}, {0.010f,0.010f,0.010f}, 1.0f}; }
    inline Material Boots()          { return {{0.045f,0.042f,0.038f}, {0.130f,0.120f,0.110f}, {0.030f,0.030f,0.028f}, 6.0f}; }
    inline Material Glove()          { return {{0.075f,0.068f,0.055f}, {0.220f,0.200f,0.160f}, {0.012f,0.010f,0.008f}, 1.0f}; }
    inline Material BagPouch()        { return {{0.115f,0.095f,0.058f}, {0.380f,0.320f,0.220f}, {0.010f,0.010f,0.008f}, 1.0f}; }
    inline Material DarkFabric()     { return {{0.055f,0.055f,0.050f}, {0.170f,0.170f,0.155f}, {0.010f,0.010f,0.010f}, 1.0f}; }

    // Weapons
    inline Material GunMetal()       { return {{0.180f,0.180f,0.190f}, {0.340f,0.340f,0.360f}, {0.550f,0.550f,0.570f}, 72.0f}; }
    inline Material GunMetalWorn()   { return {{0.160f,0.155f,0.145f}, {0.320f,0.300f,0.280f}, {0.400f,0.395f,0.385f}, 44.0f}; }
    inline Material WoodGrip()       { return {{0.160f,0.100f,0.055f}, {0.450f,0.300f,0.160f}, {0.050f,0.040f,0.025f}, 8.0f}; }
    inline Material PlayerSleeve()   { return {{0.080f,0.095f,0.120f}, {0.230f,0.270f,0.340f}, {0.020f,0.020f,0.020f}, 1.0f}; }
    inline Material PlayerGlove()    { return {{0.060f,0.058f,0.055f}, {0.220f,0.210f,0.200f}, {0.050f,0.050f,0.048f}, 8.0f}; }

    // Props
    inline Material Barrel()         { return {{0.060f,0.070f,0.055f}, {0.205f,0.225f,0.175f}, {0.180f,0.180f,0.170f}, 24.0f}; }
    inline Material BarrelRust()     { return {{0.080f,0.050f,0.035f}, {0.290f,0.190f,0.120f}, {0.080f,0.075f,0.065f}, 12.0f}; }
    inline Material Sandbag()        { return {{0.180f,0.160f,0.115f}, {0.485f,0.445f,0.340f}, {0.010f,0.010f,0.008f}, 1.0f}; }
    inline Material Tarp()           { return {{0.070f,0.080f,0.075f}, {0.200f,0.235f,0.215f}, {0.010f,0.010f,0.010f}, 1.0f}; }
}
