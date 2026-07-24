#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "Renderer/Renderer.h"

class MeshBuilder {
public:
    // ---- Primitive shapes with Material ----
    static void drawBox(const glm::vec3& pos, const glm::vec3& size, const Material& mat);
    static void drawPlane(const glm::vec3& pos, float width, float depth, const Material& mat);
    static void drawCylinder(const glm::vec3& pos, float radius, float height, int segments, const Material& mat);
    static void drawBarrel(const glm::vec3& pos, float radius, float height, const Material& bodyMat);
    static void drawBevelBox(const glm::vec3& pos, const glm::vec3& size, float bevel, const Material& mat);

    // ---- Simple flat-color (for HUD, debug) ----
    static void drawBoxFlat(const glm::vec3& pos, const glm::vec3& size, const Color& color);
    static void drawPlaneFlat(const glm::vec3& pos, float width, float depth, const Color& color);
    static void drawWireBox(const glm::vec3& pos, const glm::vec3& size, const Color& color);

    // ---- Grid floor (checkered tiles) ----
    static void drawGridFloor(const glm::vec3& pos, float totalW, float totalD,
                              float tileSize, const Material& matA, const Material& matB,
                              float yOffset = 0.001f);

private:
    static void drawQuad(const glm::vec3& v0, const glm::vec3& v1,
                         const glm::vec3& v2, const glm::vec3& v3,
                         const glm::vec3& normal);
    static void drawQuadNormals(const glm::vec3& p0, const glm::vec3& p1,
                                const glm::vec3& p2, const glm::vec3& p3);
};
