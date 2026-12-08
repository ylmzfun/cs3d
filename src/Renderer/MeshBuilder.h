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
    static void drawCrate(const glm::vec3& center, float size, const Material& body, const Material& frame);

    // ---- Simple flat-color (HUD, effects, debug) ----
    static void drawBoxFlat(const glm::vec3& pos, const glm::vec3& size, const Color& color);
    static void drawPlaneFlat(const glm::vec3& pos, float width, float depth, const Color& color);
    static void drawWireBox(const glm::vec3& pos, const glm::vec3& size, const Color& color);
    static void drawBillboardQuad(const glm::vec3& center, const glm::vec3& right,
                                  const glm::vec3& up, float width, float height, const Color& color);
    static void drawDecal(const glm::vec3& pos, const glm::vec3& normal, float size,
                          const Color& outer, const Color& inner);

    // ---- Grid floor (checkered tiles) ----
    static void drawGridFloor(const glm::vec3& pos, float totalW, float totalD,
                              float tileSize, const Material& matA, const Material& matB,
                              float yOffset = 0.001f);

private:
    static void drawQuad(const glm::vec3& v0, const glm::vec3& v1,
                         const glm::vec3& v2, const glm::vec3& v3,
                         const glm::vec3& normal);
    static void drawQuadUV(const glm::vec3& v0, const glm::vec3& v1,
                           const glm::vec3& v2, const glm::vec3& v3,
                           const glm::vec3& normal,
                           const glm::vec2& uv0, const glm::vec2& uv1,
                           const glm::vec2& uv2, const glm::vec2& uv3);
};
