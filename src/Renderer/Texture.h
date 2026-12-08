#pragma once

namespace Textures {

enum class Id {
    Sandstone,
    Concrete,
    Plaster,
    Brick,
    Floor,
    Wood,
    Metal,
    Cloth
};

// Must be called after an OpenGL context exists.
void init();

unsigned int get(Id id);

} // namespace Textures
