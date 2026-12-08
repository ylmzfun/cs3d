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

bool Ray::intersectsFace(const AABB& aabb, float* distance, glm::vec3* normal) const {
    float t = 0;
    if (!intersects(aabb, &t)) return false;
    if (distance) *distance = t;

    if (normal) {
        glm::vec3 p = origin + direction * t;
        // Pick the face the hit point lies on (nearest plane wins).
        float dx0 = fabsf(p.x - aabb.min.x);
        float dx1 = fabsf(p.x - aabb.max.x);
        float dy0 = fabsf(p.y - aabb.min.y);
        float dy1 = fabsf(p.y - aabb.max.y);
        float dz0 = fabsf(p.z - aabb.min.z);
        float dz1 = fabsf(p.z - aabb.max.z);

        float best = dx0;
        glm::vec3 n(-1, 0, 0);
        if (dx1 < best) { best = dx1; n = glm::vec3(1, 0, 0); }
        if (dy0 < best) { best = dy0; n = glm::vec3(0, -1, 0); }
        if (dy1 < best) { best = dy1; n = glm::vec3(0, 1, 0); }
        if (dz0 < best) { best = dz0; n = glm::vec3(0, 0, -1); }
        if (dz1 < best) { best = dz1; n = glm::vec3(0, 0, 1); }
        *normal = n;
    }
    return true;
}

// ---- Material::apply ----
void Material::apply() const {
    // Keep vertical architecture surfaces readable under a mostly-vertical sun:
    // ambient reflectance follows the diffuse tone instead of staying near black.
    GLfloat amb[4]  = {std::max(ambient.x,  diffuse.x  * 0.42f),
                       std::max(ambient.y,  diffuse.y  * 0.42f),
                       std::max(ambient.z,  diffuse.z  * 0.42f),
                       1.0f};
    GLfloat dif[4]  = {diffuse.x,  diffuse.y,  diffuse.z,  1.0f};
    GLfloat spec[4] = {specular.x, specular.y, specular.z, 1.0f};

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   dif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  spec);
    glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, shininess);

    if (texture != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
    } else {
        glDisable(GL_TEXTURE_2D);
    }
}
