#include "Renderer/MeshBuilder.h"
#include <cmath>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

// ============================================================
// Internal helpers
// ============================================================
static void applyMaterial(const Material& mat) {
    mat.apply();
}

void MeshBuilder::drawQuad(const glm::vec3& v0, const glm::vec3& v1,
                            const glm::vec3& v2, const glm::vec3& v3,
                            const glm::vec3& normal) {
    glNormal3f(normal.x, normal.y, normal.z);
    glVertex3f(v0.x, v0.y, v0.z);
    glVertex3f(v1.x, v1.y, v1.z);
    glVertex3f(v2.x, v2.y, v2.z);
    glVertex3f(v3.x, v3.y, v3.z);
}

void MeshBuilder::drawQuadNormals(const glm::vec3& p0, const glm::vec3& p1,
                                   const glm::vec3& p2, const glm::vec3& p3) {
    glm::vec3 u = p1 - p0;
    glm::vec3 v = p3 - p0;
    glm::vec3 n = glm::normalize(glm::cross(u, v));
    drawQuad(p0, p1, p2, p3, n);
}

// ============================================================
// Material-lit primitives
// ============================================================

void MeshBuilder::drawBox(const glm::vec3& pos, const glm::vec3& size, const Material& mat) {
    float hw = size.x * 0.5f, hh = size.y * 0.5f, hd = size.z * 0.5f;
    glm::vec3 p(pos);

    glEnable(GL_LIGHTING);
    applyMaterial(mat);
    glBegin(GL_QUADS);

    auto v = [&](float x, float y, float z) { return p + glm::vec3(x, y, z); };

    drawQuad(v(-hw,-hh, hd), v(-hw, hh, hd), v( hw, hh, hd), v( hw,-hh, hd), glm::vec3(0,0,1));
    drawQuad(v( hw,-hh,-hd), v( hw, hh,-hd), v(-hw, hh,-hd), v(-hw,-hh,-hd), glm::vec3(0,0,-1));
    drawQuad(v(-hw, hh, hd), v(-hw, hh,-hd), v( hw, hh,-hd), v( hw, hh, hd), glm::vec3(0,1,0));
    drawQuad(v(-hw,-hh,-hd), v(-hw,-hh, hd), v( hw,-hh, hd), v( hw,-hh,-hd), glm::vec3(0,-1,0));
    drawQuad(v( hw,-hh, hd), v( hw, hh, hd), v( hw, hh,-hd), v( hw,-hh,-hd), glm::vec3(1,0,0));
    drawQuad(v(-hw,-hh,-hd), v(-hw, hh,-hd), v(-hw, hh, hd), v(-hw,-hh, hd), glm::vec3(-1,0,0));

    glEnd();
    glDisable(GL_LIGHTING);
}

void MeshBuilder::drawPlane(const glm::vec3& pos, float width, float depth, const Material& mat) {
    float hw = width * 0.5f, hd = depth * 0.5f;
    glm::vec3 p(pos);

    glEnable(GL_LIGHTING);
    applyMaterial(mat);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(p.x - hw, p.y, p.z - hd);
    glVertex3f(p.x + hw, p.y, p.z - hd);
    glVertex3f(p.x + hw, p.y, p.z + hd);
    glVertex3f(p.x - hw, p.y, p.z + hd);
    glEnd();
    glDisable(GL_LIGHTING);
}

void MeshBuilder::drawCylinder(const glm::vec3& pos, float radius, float height,
                                int segments, const Material& mat) {
    glm::vec3 p(pos);
    float halfH = height * 0.5f;

    glEnable(GL_LIGHTING);
    applyMaterial(mat);

    // Side
    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++) {
        float a0 = 2.0f * M_PI * i / segments;
        float a1 = 2.0f * M_PI * (i + 1) / segments;
        float x0 = cosf(a0) * radius, z0 = sinf(a0) * radius;
        float x1 = cosf(a1) * radius, z1 = sinf(a1) * radius;

        glm::vec3 v0(p.x + x0, p.y - halfH, p.z + z0);
        glm::vec3 v1(p.x + x0, p.y + halfH, p.z + z0);
        glm::vec3 v2(p.x + x1, p.y + halfH, p.z + z1);
        glm::vec3 v3(p.x + x1, p.y - halfH, p.z + z1);

        glm::vec3 n(cosf((a0 + a1) * 0.5f), 0, sinf((a0 + a1) * 0.5f));
        drawQuad(v0, v1, v2, v3, n);
    }
    glEnd();

    // Top cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 1, 0);
    glVertex3f(p.x, p.y + halfH, p.z);
    for (int i = 0; i <= segments; i++) {
        float a = 2.0f * M_PI * i / segments;
        glVertex3f(p.x + cosf(a) * radius, p.y + halfH, p.z + sinf(a) * radius);
    }
    glEnd();

    // Bottom cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, -1, 0);
    glVertex3f(p.x, p.y - halfH, p.z);
    for (int i = segments; i >= 0; i--) {
        float a = 2.0f * M_PI * i / segments;
        glVertex3f(p.x + cosf(a) * radius, p.y - halfH, p.z + sinf(a) * radius);
    }
    glEnd();

    glDisable(GL_LIGHTING);
}

void MeshBuilder::drawBarrel(const glm::vec3& pos, float radius, float height,
                              const Material& bodyMat) {
    glm::vec3 p(pos);
    float hh = height * 0.5f;
    float bulge = radius * 0.15f;
    int segs = 16;

    glEnable(GL_LIGHTING);
    applyMaterial(bodyMat);

    // Bulging cylinder body
    glBegin(GL_QUADS);
    for (int i = 0; i < segs; i++) {
        float a0 = 2.0f * M_PI * i / segs;
        float a1 = 2.0f * M_PI * (i + 1) / segs;

        for (int j = 0; j < 4; j++) {
            float t0 = j / 4.0f;
            float t1 = (j + 1) / 4.0f;
            float bulge0 = 1.0f + sinf(t0 * M_PI) * bulge / radius;
            float bulge1 = 1.0f + sinf(t1 * M_PI) * bulge / radius;

            float r0 = radius * bulge0;
            float r1 = radius * bulge1;
            float y0 = p.y - hh + t0 * height;
            float y1 = p.y - hh + t1 * height;

            glm::vec3 v0(p.x + cosf(a0) * r0, y0, p.z + sinf(a0) * r0);
            glm::vec3 v1(p.x + cosf(a0) * r1, y1, p.z + sinf(a0) * r1);
            glm::vec3 v2(p.x + cosf(a1) * r1, y1, p.z + sinf(a1) * r1);
            glm::vec3 v3(p.x + cosf(a1) * r0, y0, p.z + sinf(a1) * r0);

            glm::vec3 n(cosf((a0 + a1) * 0.5f), 0, sinf((a0 + a1) * 0.5f));
            drawQuad(v0, v1, v2, v3, n);
        }
    }
    glEnd();

    // Top/bottom rings
    Material ringMat({0.05f,0.05f,0.05f}, {0.30f,0.30f,0.32f}, {0.5f,0.5f,0.5f}, 32.0f);
    applyMaterial(ringMat);

    for (int cap = 0; cap < 2; cap++) {
        float y = p.y + (cap == 0 ? -hh : hh);
        float sign = cap == 0 ? -1.0f : 1.0f;

        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, sign, 0);
        glVertex3f(p.x, y, p.z);
        for (int i = 0; i <= segs; i++) {
            float a = (cap == 0 ? i : segs - i) * 2.0f * M_PI / segs;
            glVertex3f(p.x + cosf(a) * radius, y, p.z + sinf(a) * radius);
        }
        glEnd();
    }

    glDisable(GL_LIGHTING);
}

void MeshBuilder::drawBevelBox(const glm::vec3& pos, const glm::vec3& size,
                                float bevel, const Material& mat) {
    // Beveled box = main box + 12 bevel edges (simplified: just reduce size)
    // For simplicity, draw main box slightly smaller
    float bw = bevel * 2.0f;
    glm::vec3 innerSize(size.x - bw, size.y - bw, size.z - bw);
    if (innerSize.x > 0 && innerSize.y > 0 && innerSize.z > 0) {
        drawBox(pos, innerSize, mat);
    }
}

// ============================================================
// Flat-color primitives (no lighting)
// ============================================================

void MeshBuilder::drawBoxFlat(const glm::vec3& pos, const glm::vec3& size, const Color& color) {
    float hw = size.x * 0.5f, hh = size.y * 0.5f, hd = size.z * 0.5f;
    glm::vec3 p(pos);

    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    glColor4f(color.r, color.g, color.b, color.a);

    auto v = [&](float x, float y, float z) { return p + glm::vec3(x, y, z); };

    drawQuad(v(-hw,-hh, hd), v(-hw, hh, hd), v( hw, hh, hd), v( hw,-hh, hd), glm::vec3(0,0,1));
    drawQuad(v( hw,-hh,-hd), v( hw, hh,-hd), v(-hw, hh,-hd), v(-hw,-hh,-hd), glm::vec3(0,0,-1));
    drawQuad(v(-hw, hh, hd), v(-hw, hh,-hd), v( hw, hh,-hd), v( hw, hh, hd), glm::vec3(0,1,0));
    drawQuad(v(-hw,-hh,-hd), v(-hw,-hh, hd), v( hw,-hh, hd), v( hw,-hh,-hd), glm::vec3(0,-1,0));
    drawQuad(v( hw,-hh, hd), v( hw, hh, hd), v( hw, hh,-hd), v( hw,-hh,-hd), glm::vec3(1,0,0));
    drawQuad(v(-hw,-hh,-hd), v(-hw, hh,-hd), v(-hw, hh, hd), v(-hw,-hh, hd), glm::vec3(-1,0,0));

    glEnd();
}

void MeshBuilder::drawPlaneFlat(const glm::vec3& pos, float width, float depth, const Color& color) {
    float hw = width * 0.5f, hd = depth * 0.5f;
    glm::vec3 p(pos);

    glDisable(GL_LIGHTING);
    glBegin(GL_QUADS);
    glColor4f(color.r, color.g, color.b, color.a);
    glNormal3f(0, 1, 0);
    glVertex3f(p.x - hw, p.y, p.z - hd);
    glVertex3f(p.x + hw, p.y, p.z - hd);
    glVertex3f(p.x + hw, p.y, p.z + hd);
    glVertex3f(p.x - hw, p.y, p.z + hd);
    glEnd();
}

void MeshBuilder::drawWireBox(const glm::vec3& pos, const glm::vec3& size, const Color& color) {
    float hw = size.x * 0.5f, hh = size.y * 0.5f, hd = size.z * 0.5f;
    glm::vec3 p(pos);
    glm::vec3 c[8] = {
        p + glm::vec3(-hw,-hh,-hd), p + glm::vec3( hw,-hh,-hd),
        p + glm::vec3( hw, hh,-hd), p + glm::vec3(-hw, hh,-hd),
        p + glm::vec3(-hw,-hh, hd), p + glm::vec3( hw,-hh, hd),
        p + glm::vec3( hw, hh, hd), p + glm::vec3(-hw, hh, hd)
    };

    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);
    glColor4f(color.r, color.g, color.b, color.a);
    for (int f = 0; f < 2; f++) {
        int off = f * 4;
        for (int i = 0; i < 4; i++) {
            glVertex3fv(&c[off + i].x);
            glVertex3fv(&c[off + (i + 1) % 4].x);
        }
    }
    for (int i = 0; i < 4; i++) {
        glVertex3fv(&c[i].x);
        glVertex3fv(&c[i + 4].x);
    }
    glEnd();
}

// ============================================================
// Grid floor
// ============================================================
void MeshBuilder::drawGridFloor(const glm::vec3& pos, float totalW, float totalD,
                                 float tileSize, const Material& matA, const Material& matB,
                                 float yOffset) {
    int cols = static_cast<int>(totalW / tileSize);
    int rows = static_cast<int>(totalD / tileSize);
    float startX = pos.x - totalW * 0.5f;
    float startZ = pos.z - totalD * 0.5f;
    float y = pos.y + yOffset;

    glEnable(GL_LIGHTING);

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            const Material& mat = ((r + c) % 2 == 0) ? matA : matB;
            applyMaterial(mat);

            float x0 = startX + c * tileSize;
            float z0 = startZ + r * tileSize;
            float x1 = x0 + tileSize;
            float z1 = z0 + tileSize;

            glBegin(GL_QUADS);
            glNormal3f(0, 1, 0);
            glVertex3f(x0, y, z0);
            glVertex3f(x1, y, z0);
            glVertex3f(x1, y, z1);
            glVertex3f(x0, y, z1);
            glEnd();
        }
    }

    glDisable(GL_LIGHTING);
}
