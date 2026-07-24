#include "Renderer/Renderer.h"
#include <algorithm>
#include <limits>
#include <cmath>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

// ---- Ray::intersects (robust slab method) ----
bool Ray::intersects(const AABB& aabb, float* distance) const {
    float tmin = -std::numeric_limits<float>::infinity();
    float tmax =  std::numeric_limits<float>::infinity();

    // X axis
    if (fabsf(direction.x) < 1e-8f) {
        if (origin.x < aabb.min.x || origin.x > aabb.max.x) return false;
    } else {
        float t1 = (aabb.min.x - origin.x) / direction.x;
        float t2 = (aabb.max.x - origin.x) / direction.x;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) return false;
    }

    // Y axis
    if (fabsf(direction.y) < 1e-8f) {
        if (origin.y < aabb.min.y || origin.y > aabb.max.y) return false;
    } else {
        float t1 = (aabb.min.y - origin.y) / direction.y;
        float t2 = (aabb.max.y - origin.y) / direction.y;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) return false;
    }

    // Z axis
    if (fabsf(direction.z) < 1e-8f) {
        if (origin.z < aabb.min.z || origin.z > aabb.max.z) return false;
    } else {
        float t1 = (aabb.min.z - origin.z) / direction.z;
        float t2 = (aabb.max.z - origin.z) / direction.z;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        if (tmin > tmax) return false;
    }

    // Ray starts after the box
    if (tmax < 0) return false;

    if (distance) *distance = tmin >= 0 ? tmin : tmax;
    return true;
}

// ---- Material::apply ----
void Material::apply() const {
    GLfloat amb[4]  = {ambient.x,  ambient.y,  ambient.z,  1.0f};
    GLfloat dif[4]  = {diffuse.x,  diffuse.y,  diffuse.z,  1.0f};
    GLfloat spec[4] = {specular.x, specular.y, specular.z, 1.0f};

    glMaterialfv(GL_FRONT, GL_AMBIENT,   amb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE,   dif);
    glMaterialfv(GL_FRONT, GL_SPECULAR,  spec);
    glMaterialf (GL_FRONT, GL_SHININESS, shininess);
}
