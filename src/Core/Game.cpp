#include "Core/Game.h"
#include "Core/App.h"
#include "Player/FPSController.h"
#include "Weapons/WeaponSystem.h"
#include "Enemy/EnemyAI.h"
#include "UI/GameHUD.h"
#include "Audio/Audio.h"
#include "Renderer/Texture.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

Game::Game(App* app) : _app(app) {}

Game::~Game() {
    saveSettings();
    if (_mapDisplayList != 0) {
        glDeleteLists(_mapDisplayList, 1);
        _mapDisplayList = 0;
    }
    delete _player;
    delete _weaponSys;
    delete _hud;
    delete _audio;
    for (auto* e : _enemies) delete e;
}

namespace {
std::filesystem::path settingsPath() {
    const char* home = getenv("HOME");
    std::filesystem::path dir = home
        ? std::filesystem::path(home) / "Library" / "Application Support" / "CS3D"
        : std::filesystem::path(".");
    return dir / "settings.ini";
}

const LoadoutInfo kLoadouts[] = {
    {"ASSAULT", "AK-47", "BALANCED RIFLE", 1, 2, 100, 1, 1},
    {"BREACHER", "NOVA", "CLOSE QUARTERS", 2, 2, 50, 2, 1},
    {"OVERWATCH", "AWP", "LONG RANGE", 3, 1, 50, 1, 1},
    {"VANGUARD", "MP5", "FAST ROTATION", 4, 3, 100, 2, 2},
};

const OperatorInfo kOperators[] = {
    {"RANGER", "BALANCED", 100, 100, glm::vec3(0.95f, 0.60f, 0.20f)},
    {"GHOST", "RECON", 90, 110, glm::vec3(0.28f, 0.82f, 0.95f)},
    {"TITAN", "BREACHER", 120, 90, glm::vec3(0.95f, 0.34f, 0.28f)},
};

const SceneInfo kScenes[] = {
    {
        "DUST DAY", "CLEAR SKIES  /  WARM HAZE",
        glm::vec3(0.34f, 0.50f, 0.72f), glm::vec3(0.86f, 0.80f, 0.68f),
        glm::vec3(0.78f, 0.73f, 0.64f), glm::vec3(0.60f, 0.60f, 0.63f),
        glm::vec3(0.75f, 0.71f, 0.62f), glm::vec3(-0.45f, 0.62f, 0.64f),
        glm::vec3(0.24f, 0.27f, 0.33f), glm::vec3(0.50f, -0.30f, -0.50f),
        55.0f, 165.0f,
        glm::vec3(1.00f, 0.90f, 0.66f), 0.79f, 0.78f, 22.0f
    },
    {
        "DUSK SIEGE", "LOW SUN  /  ORANGE FOG",
        glm::vec3(0.16f, 0.15f, 0.33f), glm::vec3(0.95f, 0.46f, 0.20f),
        glm::vec3(0.58f, 0.32f, 0.24f), glm::vec3(0.38f, 0.31f, 0.38f),
        glm::vec3(0.95f, 0.42f, 0.20f), glm::vec3(-0.72f, 0.16f, 0.52f),
        glm::vec3(0.22f, 0.20f, 0.35f), glm::vec3(0.55f, -0.25f, -0.55f),
        45.0f, 145.0f,
        glm::vec3(1.00f, 0.55f, 0.18f), 0.78f, 0.40f, 34.0f
    },
    {
        "NIGHT RAID", "MOONLIT  /  LOW VISIBILITY",
        glm::vec3(0.015f, 0.03f, 0.08f), glm::vec3(0.08f, 0.14f, 0.25f),
        glm::vec3(0.06f, 0.09f, 0.16f), glm::vec3(0.20f, 0.23f, 0.33f),
        glm::vec3(0.45f, 0.55f, 0.75f), glm::vec3(-0.38f, 0.62f, 0.30f),
        glm::vec3(0.05f, 0.08f, 0.16f), glm::vec3(0.55f, -0.30f, -0.55f),
        32.0f, 110.0f,
        glm::vec3(0.72f, 0.84f, 1.00f), 0.70f, 0.78f, 18.0f
    },
};

const DifficultyInfo kDifficulties[] = {
    {"RECRUIT", "FEWER HOSTILES  /  SOFTER AIM", 5, 0.75f, 1.25f, 0.90f},
    {"VETERAN", "STANDARD THREAT", 7, 1.00f, 1.00f, 1.00f},
    {"ELITE", "FULL CONTACT  /  SHARPER AIM", 7, 1.35f, 0.72f, 1.12f},
};

const OutfitInfo kOutfits[] = {
    {"URBAN", "WARM ORANGE  /  STANDARD SLEEVE", glm::vec3(0.95f, 0.60f, 0.20f)},
    {"DESERT", "SAND GOLD  /  DUST CAMO", glm::vec3(0.90f, 0.74f, 0.34f)},
    {"ARCTIC", "COOL CYAN  /  COLD WEATHER", glm::vec3(0.28f, 0.82f, 0.95f)},
};

const PeripheralInfo kPeripherals[] = {
    {"PRECISION", "LOW SENS  /  CYAN RETICLE", 0.09f, 3},
    {"STANDARD", "BALANCED  /  GREEN RETICLE", 0.11f, 0},
    {"SPEED", "HIGH SENS  /  YELLOW RETICLE", 0.14f, 2},
};
} // namespace

int Game::getLoadoutCount() const {
    return static_cast<int>(sizeof(kLoadouts) / sizeof(kLoadouts[0]));
}

int Game::getOperatorCount() const {
    return static_cast<int>(sizeof(kOperators) / sizeof(kOperators[0]));
}

int Game::getSceneCount() const {
    return static_cast<int>(sizeof(kScenes) / sizeof(kScenes[0]));
}

int Game::getDifficultyCount() const {
    return static_cast<int>(sizeof(kDifficulties) / sizeof(kDifficulties[0]));
}

int Game::getOutfitCount() const {
    return static_cast<int>(sizeof(kOutfits) / sizeof(kOutfits[0]));
}

int Game::getPeripheralCount() const {
    return static_cast<int>(sizeof(kPeripherals) / sizeof(kPeripherals[0]));
}

const LoadoutInfo& Game::getLoadoutInfo(int index) const {
    return kLoadouts[std::clamp(index, 0, getLoadoutCount() - 1)];
}

const OperatorInfo& Game::getOperatorInfo(int index) const {
    return kOperators[std::clamp(index, 0, getOperatorCount() - 1)];
}

const SceneInfo& Game::getSceneInfo(int index) const {
    return kScenes[std::clamp(index, 0, getSceneCount() - 1)];
}

const DifficultyInfo& Game::getDifficultyInfo(int index) const {
    return kDifficulties[std::clamp(index, 0, getDifficultyCount() - 1)];
}

const OutfitInfo& Game::getOutfitInfo(int index) const {
    return kOutfits[std::clamp(index, 0, getOutfitCount() - 1)];
}

const PeripheralInfo& Game::getPeripheralInfo(int index) const {
    return kPeripherals[std::clamp(index, 0, getPeripheralCount() - 1)];
}

glm::vec3 Game::getAccentColor() const {
    return getOutfitInfo(_outfitIndex).accent;
}

float Game::getDifficultyDamageScale() const {
    return getDifficultyInfo(_difficultyIndex).damageScale;
}

float Game::getDifficultyReactionScale() const {
    return getDifficultyInfo(_difficultyIndex).reactionScale;
}

float Game::getDifficultyHealthScale() const {
    return getDifficultyInfo(_difficultyIndex).healthScale;
}

void Game::loadSettings() {
    std::filesystem::path path = settingsPath();
    std::ifstream in(path);
    if (!in) return;

    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);
        try {
            if (key == "sensitivity") {
                _sensitivity = std::clamp(std::stof(value), 0.02f, 0.30f);
            } else if (key == "volume") {
                _masterVolume = std::clamp(std::stof(value), 0.0f, 1.0f);
            } else if (key == "muted") {
                _muted = std::stoi(value) != 0;
            } else if (key == "crosshair") {
                _crosshairColorIndex = std::clamp(std::stoi(value), 0, 3);
            } else if (key == "loadout") {
                _loadoutIndex = std::clamp(std::stoi(value), 0, getLoadoutCount() - 1);
            } else if (key == "operator") {
                _operatorIndex = std::clamp(std::stoi(value), 0, getOperatorCount() - 1);
            } else if (key == "scene") {
                _sceneIndex = std::clamp(std::stoi(value), 0, getSceneCount() - 1);
            } else if (key == "difficulty") {
                _difficultyIndex = std::clamp(std::stoi(value), 0, getDifficultyCount() - 1);
            } else if (key == "outfit") {
                _outfitIndex = std::clamp(std::stoi(value), 0, getOutfitCount() - 1);
            } else if (key == "peripheral") {
                _peripheralIndex = std::clamp(std::stoi(value), 0, getPeripheralCount() - 1);
            }
        } catch (...) {
            // Corrupt settings line: keep the default.
        }
    }
}

void Game::saveSettings() {
    std::filesystem::path path = settingsPath();
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    std::ofstream out(path);
    if (!out) return;
    out << "sensitivity=" << _sensitivity << "\n";
    out << "volume=" << _masterVolume << "\n";
    out << "muted=" << (_muted ? 1 : 0) << "\n";
    out << "crosshair=" << _crosshairColorIndex << "\n";
    out << "loadout=" << _loadoutIndex << "\n";
    out << "operator=" << _operatorIndex << "\n";
    out << "scene=" << _sceneIndex << "\n";
    out << "difficulty=" << _difficultyIndex << "\n";
    out << "outfit=" << _outfitIndex << "\n";
    out << "peripheral=" << _peripheralIndex << "\n";
}

void Game::buildStaticMap() {
    if (_mapDisplayList != 0) return;
    _mapDisplayList = glGenLists(1);
    if (_mapDisplayList == 0) return;
    glNewList(_mapDisplayList, GL_COMPILE);
    renderStaticGeometry();
    glEndList();
}

Material Game::wallMaterial(WallType type, const glm::vec3& pos) const {
    Material m;
    switch (type) {
        case WallType::Sandstone:      m = Materials::Sandstone(); break;
        case WallType::SandstoneLight: m = Materials::SandstoneLight(); break;
        case WallType::Plaster:        m = Materials::Plaster(); break;
        case WallType::Brick:          m = Materials::Brick(); break;
        case WallType::Crate:          m = Materials::Crate(); break;
        case WallType::Metal:          m = Materials::DarkMetal(); break;
        case WallType::Concrete:       m = Materials::Concrete(); break;
    }

    // Subtle per-wall tonal variation so long walls don't look like one flat slab.
    float h = fmodf(fabsf(sinf(pos.x * 12.9898f + pos.z * 78.233f) * 43758.5453f), 1.0f);
    float tint = 0.93f + h * 0.12f;
    m.diffuse *= tint;
    m.ambient *= tint;
    return m;
}

void Game::addWall(float x, float z, float sx, float sz, WallType type, float height) {
    addWallBox(x, z, sx, sz, type, 0.0f, height);
}

void Game::addWallBox(float x, float z, float sx, float sz, WallType type,
                      float baseY, float height) {
    WallData w;
    w.position = glm::vec3(x, baseY + height * 0.5f, z);
    w.size = glm::vec3(sx, height, sz);
    w.type = type;
    w.aabb.min = glm::vec3(x - sx * 0.5f, baseY, z - sz * 0.5f);
    w.aabb.max = glm::vec3(x + sx * 0.5f, baseY + height, z + sz * 0.5f);
    _walls.push_back(w);
}

void Game::addBarrel(float x, float z, float radius, float height) {
    WallData w;
    w.position = glm::vec3(x, height * 0.5f, z);
    w.size = glm::vec3(radius * 2, height, radius * 2);
    w.type = WallType::Metal;
    w.isBarrel = true;
    w.barrelRadius = radius;
    w.aabb.min = glm::vec3(x - radius, 0, z - radius);
    w.aabb.max = glm::vec3(x + radius, height, z + radius);
    _walls.push_back(w);
}

void Game::addCrate(float x, float z, float size, float baseY) {
    WallData w;
    w.position = glm::vec3(x, baseY + size * 0.5f, z);
    w.size = glm::vec3(size, size, size);
    w.type = WallType::Crate;
    w.isCrate = true;
    w.aabb.min = glm::vec3(x - size * 0.5f, baseY, z - size * 0.5f);
    w.aabb.max = glm::vec3(x + size * 0.5f, baseY + size, z + size * 0.5f);
    _walls.push_back(w);
}

void Game::addSandbag(float x, float z, float width, float depth, int layers) {
    WallData w;
    float height = layers * 0.30f;
    w.position = glm::vec3(x, height * 0.5f, z);
    w.size = glm::vec3(width, height, depth);
    w.type = WallType::Concrete;
    w.isSandbag = true;
    w.aabb.min = glm::vec3(x - width * 0.5f, 0, z - depth * 0.5f);
    w.aabb.max = glm::vec3(x + width * 0.5f, height, z + depth * 0.5f);
    _walls.push_back(w);
}

void Game::setupLighting() {
    const SceneInfo& scene = getSceneInfo(_sceneIndex);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);

    GLfloat ambient[] = {scene.ambient.r, scene.ambient.g, scene.ambient.b, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);

    GLfloat sunPos[]  = {scene.sunPosition.x, scene.sunPosition.y, scene.sunPosition.z, 0.0f};
    GLfloat sunDiff[] = {scene.sunDiffuse.r, scene.sunDiffuse.g, scene.sunDiffuse.b, 1.0f};
    GLfloat sunSpec[] = {0.18f, 0.18f, 0.17f, 1.0f};
    GLfloat sunAmb[]  = {0.0f, 0.0f, 0.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  sunDiff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sunSpec);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  sunAmb);

    GLfloat fillPos[]  = {scene.fillPosition.x, scene.fillPosition.y, scene.fillPosition.z, 0.0f};
    GLfloat fillDiff[] = {scene.fillDiffuse.r, scene.fillDiffuse.g, scene.fillDiffuse.b, 1.0f};
    GLfloat fillSpec[] = {0.0f, 0.0f, 0.0f, 1.0f};
    glLightfv(GL_LIGHT1, GL_POSITION, fillPos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE,  fillDiff);
    glLightfv(GL_LIGHT1, GL_SPECULAR, fillSpec);

    glEnable(GL_FOG);
    GLfloat fogColor[] = {scene.fogColor.r, scene.fogColor.g, scene.fogColor.b, 1.0f};
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, scene.fogStart);
    glFogf(GL_FOG_END, scene.fogEnd);
}

void Game::buildMapShell() {
    const float MAP = 60.0f;
    const float H = MAP * 0.5f;   // 30

    // ========================================
    // Outer boundary — tall sandstone walls
    // ========================================
    addWall(0, -H, MAP, 0.6f, WallType::SandstoneLight, 4.4f);
    addWall(0,  H, MAP, 0.6f, WallType::SandstoneLight, 4.4f);
    addWall(-H, 0, 0.6f, MAP, WallType::SandstoneLight, 4.4f);
    addWall( H, 0, 0.6f, MAP, WallType::SandstoneLight, 4.4f);

    // ========================================
    // Spawn courtyard wall (south) — three doorways
    // ========================================
    addWall(-28.5f, 14, 3.0f, 0.5f, WallType::Plaster, 3.4f);
    addWall(-10.5f, 14, 15.0f, 0.5f, WallType::Plaster, 3.4f);
    addWall( 10.5f, 14, 15.0f, 0.5f, WallType::Plaster, 3.4f);
    addWall( 28.5f, 14, 3.0f, 0.5f, WallType::Plaster, 3.4f);

    // ========================================
    // North wall — A / mid / B entrances
    // ========================================
    addWall(-28.5f, -22, 3.0f, 0.5f, WallType::SandstoneLight, 3.4f);
    addWall(-10.5f, -22, 15.0f, 0.5f, WallType::Sandstone, 3.4f);
    addWall( 10.5f, -22, 15.0f, 0.5f, WallType::Sandstone, 3.4f);
    addWall( 28.5f, -22, 3.0f, 0.5f, WallType::SandstoneLight, 3.4f);

    // ========================================
    // Door frames — posts + lintels on the three entrances
    // ========================================
    float doorPosts[6] = {-27.0f, -18.0f, -3.0f, 3.0f, 18.0f, 27.0f};
    for (float x : doorPosts) {
        addWallBox(x, 14, 0.32f, 0.9f, WallType::Concrete, 0.0f, 3.4f);
        addWallBox(x, -22, 0.32f, 0.9f, WallType::Concrete, 0.0f, 3.4f);
    }
    addWallBox(-22.5f, 14, 9.0f, 0.9f, WallType::Concrete, 2.9f, 0.45f);
    addWallBox(  0.0f, 14, 6.0f, 0.9f, WallType::Concrete, 2.9f, 0.45f);
    addWallBox( 22.5f, 14, 9.0f, 0.9f, WallType::Concrete, 2.9f, 0.45f);
    addWallBox(-22.5f, -22, 9.0f, 0.9f, WallType::Concrete, 2.9f, 0.45f);
    addWallBox(  0.0f, -22, 6.0f, 0.9f, WallType::Concrete, 2.9f, 0.45f);
    addWallBox( 22.5f, -22, 9.0f, 0.9f, WallType::Concrete, 2.9f, 0.45f);

    _playerSpawn = glm::vec3(0, 0, 26);
    _enemySpawns = {
        glm::vec3(-26, 0, -23),
        glm::vec3(-19, 0, -27),
        glm::vec3( 26, 0, -23),
        glm::vec3( 19, 0, -27),
        glm::vec3(  0, 0, -16),
        glm::vec3(-22, 0,  -1),
        glm::vec3( 22, 0,  -1),
    };
}

// Dust day: brick mid corridor with two long lanes.
void Game::buildDustMid() {
    addWall(-3.2f, 1.0f, 0.5f, 26.0f, WallType::Brick, 3.2f);
    addWall( 3.2f, 1.0f, 0.5f, 26.0f, WallType::Brick, 3.2f);

    addWall(-16, -19, 0.5f, 6.0f, WallType::Concrete, 3.2f);
    addWall(-16,  -6, 0.5f, 8.0f, WallType::Concrete, 3.2f);
    addWall(-16,   9, 0.5f, 10.0f, WallType::Concrete, 3.2f);

    addWall(16, -19, 0.5f, 6.0f, WallType::Concrete, 3.2f);
    addWall(16,  -6, 0.5f, 8.0f, WallType::Concrete, 3.2f);
    addWall(16,   9, 0.5f, 10.0f, WallType::Concrete, 3.2f);

    addCrate(-8, -13, 1.7f);
    addCrate(8, -13, 1.7f);
    addCrate(0, -18, 1.2f);

    addCrate(-25, -6, 1.8f);
    addCrate(-22.8f, -6, 1.3f);
    addCrate(25, -6, 1.8f);
    addCrate(22.8f, -6, 1.3f);

    addCrate(-1.4f, 6, 1.5f);
    addCrate(1.5f, -4, 1.5f);

    addSandbag(  2, 9.0f, 1.8f, 0.8f, 3);
    addSandbag(-24, -13.0f, 1.8f, 0.8f, 3);
    addSandbag( 24, -13.0f, 1.8f, 0.8f, 3);
}

// Dusk siege: open central yard with sandbag firing lines and long sightlines.
void Game::buildSiegeMid() {
    addWall(-16, -19, 0.5f, 6.0f, WallType::Concrete, 3.2f);
    addWall(-16,   9, 0.5f, 10.0f, WallType::Concrete, 3.2f);
    addWall(16, -19, 0.5f, 6.0f, WallType::Concrete, 3.2f);
    addWall(16,   9, 0.5f, 10.0f, WallType::Concrete, 3.2f);

    addSandbag(-7,  6.0f, 3.0f, 0.8f, 2);
    addSandbag( 7,  6.0f, 3.0f, 0.8f, 2);
    addSandbag(-7, -6.0f, 3.0f, 0.8f, 2);
    addSandbag( 7, -6.0f, 3.0f, 0.8f, 2);
    addSandbag( 0, -14.0f, 2.4f, 0.8f, 2);

    addCrate(-10, -14, 1.7f);
    addCrate( 10, -14, 1.7f);
    addCrate(-20,  -4, 1.8f);
    addCrate( 20,  -4, 1.8f);
    addCrate(-4,    2, 1.5f);
    addCrate( 4,   -2, 1.5f);

    addBarrel(-24, 4, 0.5f, 1.25f);
    addBarrel( 24, 4, 0.5f, 1.25f);
}

// Night raid: shipping-container corridors for close-range fights.
void Game::buildContainerMid() {
    addWall(-16, -19, 0.5f, 6.0f, WallType::Concrete, 3.2f);
    addWall(-16,  -6, 0.5f, 8.0f, WallType::Concrete, 3.2f);
    addWall(-16,   9, 0.5f, 10.0f, WallType::Concrete, 3.2f);

    addWall(16, -19, 0.5f, 6.0f, WallType::Concrete, 3.2f);
    addWall(16,  -6, 0.5f, 8.0f, WallType::Concrete, 3.2f);
    addWall(16,   9, 0.5f, 10.0f, WallType::Concrete, 3.2f);

    addWall(-10, -6, 9.0f, 2.4f, WallType::Metal, 3.0f);
    addWall( 10, -6, 9.0f, 2.4f, WallType::Metal, 3.0f);
    addWall(  0,  4, 2.4f, 6.0f, WallType::Metal, 3.0f);
    addWall(-12,  9, 2.4f, 10.0f, WallType::Metal, 3.0f);
    addWall( 12,  9, 2.4f, 10.0f, WallType::Metal, 3.0f);

    addCrate(-13, -1, 1.6f);
    addCrate( 13, -1, 1.6f);
    addBarrel(-14, -10, 0.5f, 1.25f);
    addBarrel( 14, -10, 0.5f, 1.25f);
}

void Game::generateMap() {
    _walls.clear();
    buildMapShell();

    if (_sceneIndex == 1) buildSiegeMid();
    else if (_sceneIndex >= 2) buildContainerMid();
    else buildDustMid();

    // ========================================
    // A site cover (north-west)
    // ========================================
    addCrate(-24, -26, 1.8f);
    addCrate(-24, -26, 1.1f, 1.8f);
    addCrate(-19, -24, 1.4f);
    addBarrel(-28, -24, 0.5f, 1.25f);
    addBarrel(-27, -28, 0.5f, 1.25f);

    // ========================================
    // B site cover (north-east)
    // ========================================
    addCrate(24, -26, 1.8f);
    addCrate(24, -26, 1.1f, 1.8f);
    addCrate(19, -24, 1.4f);
    addBarrel(28, -24, 0.5f, 1.25f);
    addBarrel(27, -28, 0.5f, 1.25f);

    // ========================================
    // Spawn courtyard cover
    // ========================================
    addCrate(-10, 21, 1.8f);
    addCrate(10, 21, 1.8f);
    addBarrel(-20, 24, 0.5f, 1.25f);
    addBarrel(20, 24, 0.5f, 1.25f);

    addSandbag(-21, -20.5f, 2.4f, 0.8f, 3);
    addSandbag( 21, -20.5f, 2.4f, 0.8f, 3);
    addSandbag( -6, 18.0f, 1.8f, 0.8f, 2);
}

void Game::rebuildMap() {
    generateMap();
    if (_mapDisplayList != 0) {
        glDeleteLists(_mapDisplayList, 1);
        _mapDisplayList = 0;
    }
    buildStaticMap();
}

void Game::init() {
    Textures::init();
    loadSettings();
    setupLighting();
    generateMap();
    buildStaticMap();

    _inMenu = true;
    _menuFocus = 0;
    _menuTab = 0;
    _menuHover = -1;
    _menuInputPrimed = false;
    _menuTabWasDown = false;

    _money = 1000;
    _moneyPopupTimer = 0.0f;
    _moneyPopupAmount = 0;
    _lastRoundReward = 0;
    _lossStreak = 0;
    _buyMenuOpen = false;
    _buyMenuHover = -1;
    _buyKeyWasDown = false;
    _buyMouseWasDown = false;
    _roundRewardGranted = false;
    for (bool& down : _buyChoiceDown) down = false;

    _roundTimeLeft = _roundTimeLimit;
    _audio = new Audio();
    _audio->init();
    _audio->setMasterVolume(_muted ? 0.0f : _masterVolume);
    _player = new FPSController(this, _playerSpawn);
    _player->setMouseSensitivity(_sensitivity);
    _weaponSys = new WeaponSystem(this);
    _hud = new GameHUD(this);

    _grenadeCount = 2;
    _flashCount = 1;
    _smokeCount = 1;
    _grenadeProjectiles.clear();
    _smokeClouds.clear();
    _grenadeKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_G) == GLFW_PRESS;
    _flashKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_H) == GLFW_PRESS;
    _smokeKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_V) == GLFW_PRESS;
    _flashAlpha = 0.0f;

    _bombPlanted = false;
    _wonByBomb = false;
    _bombDefused = false;
    _bombPos = glm::vec3(0);
    _bombTimer = 0.0f;
    _bombBeepTimer = 0.0f;
    _plantProgress = 0.0f;

    for (size_t i = 0; i < _enemySpawns.size(); i++) {
        _enemies.push_back(new EnemyAI(this, _enemySpawns[i], static_cast<int>(i)));
    }

    _app->releaseCursor();
    saveSettings();
}

void Game::update(float delta) {
    if (_inMenu) {
        updateMenuInput(delta);
        _hud->update(delta);
        return;
    }

    _moneyPopupTimer = std::max(0.0f, _moneyPopupTimer - delta);

    auto* window = _app->getWindow();
    if (_buyMenuOpen) {
        updateBuyMenuInput();
        _hud->update(delta);
        return;
    }

    updateSystemInput();
    if (_paused) {
        _grenadeKeyWasDown = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
        _flashKeyWasDown = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
        _smokeKeyWasDown = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
        return;
    }

    bool buyNow = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;
    if (buyNow && !_buyKeyWasDown && _roundState == RoundState::Playing && isInBuyZone()) {
        setBuyMenuOpen(true);
        _buyKeyWasDown = true;
        for (bool& down : _buyChoiceDown) down = false;
        _hud->update(delta);
        return;
    }
    _buyKeyWasDown = buyNow;

    if (_roundState == RoundState::Playing && _buyPhaseTimer > 0.0f) {
        _buyPhaseTimer = std::max(0.0f, _buyPhaseTimer - delta);
        _hud->update(delta);
        return;
    }

    updateEffects(delta);

    bool gNow = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
    bool hNow = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
    bool vNow = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
    if (_roundState == RoundState::Playing) {
        if (gNow && !_grenadeKeyWasDown) throwGrenade();
        if (hNow && !_flashKeyWasDown) throwFlashbang();
        if (vNow && !_smokeKeyWasDown) throwSmoke();
    }
    _grenadeKeyWasDown = gNow;
    _flashKeyWasDown = hNow;
    _smokeKeyWasDown = vNow;

    if (_roundState == RoundState::Dead) {
        _player->update(delta);
        _weaponSys->update(delta);
        _hud->update(delta);

        bool spaceNow = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (spaceNow && !_spaceWasDown) {
            _spaceWasDown = true;
            restart();
            return;
        }
        _spaceWasDown = spaceNow;
        return;
    }

    if (_roundState == RoundState::Won || _roundState == RoundState::Lost) {
        _roundTimer += delta;
        _player->update(delta);
        if (_roundState == RoundState::Won) {
            _weaponSys->update(delta);
            for (auto* enemy : _enemies) enemy->update(delta);
        }
        _hud->update(delta);
        if (_roundTimer > 3.0f) {
            _spaceWasDown = false;
            restart();
        }
        return;
    }

    _player->update(delta);
    _weaponSys->update(delta);
    updateBomb(delta);

    for (auto* enemy : _enemies) enemy->update(delta);
    updateGrenades(delta);
    _hud->update(delta);

    // Track Space at all times so dying while jump is held doesn't instantly
    // trigger a restart on the death screen.
    bool spaceNow = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    _spaceWasDown = spaceNow;

    if (_player->isDead()) {
        _roundState = RoundState::Dead;
        _roundTimer = 0.0f;
        _deaths++;
        awardRound(false);
        setBuyMenuOpen(false);
        if (_weaponSys) _weaponSys->cancelScope();
        return;
    }

    bool allDead = !_enemies.empty();
    for (auto* enemy : _enemies) {
        if (!enemy->isDead()) { allDead = false; break; }
    }
    if (allDead && !_wonByBomb) {
        _roundState = RoundState::Won;
        _wonByBomb = false;
        _bombPlanted = false;
        _bombTimer = 0.0f;
        _roundTimer = 0.0f;
        awardRound(true);
        setBuyMenuOpen(false);
        if (_weaponSys) _weaponSys->cancelScope();
        return;
    }

    if (_roundState == RoundState::Playing && !_bombPlanted) {
        _roundTimeLeft -= delta;
        if (_roundTimeLeft <= 0.0f) {
            _roundTimeLeft = 0.0f;
            _roundState = RoundState::Lost;
            _roundTimer = 0.0f;
            awardRound(false);
            setBuyMenuOpen(false);
            if (_weaponSys) _weaponSys->cancelScope();
        }
    }
}

void Game::updateMenuInput(float delta) {
    (void)delta;
    auto* window = _app->getWindow();

    bool upNow = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    bool downNow = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
    bool leftNow = glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    bool rightNow = glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    bool enterNow = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS ||
                    glfwGetKey(window, GLFW_KEY_KP_ENTER) == GLFW_PRESS;
    bool tabNow = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
    bool escNow = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    bool mouseNow = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

    int winW = 1, winH = 1, fbW = 1, fbH = 1;
    glfwGetWindowSize(window, &winW, &winH);
    glfwGetFramebufferSize(window, &fbW, &fbH);
    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    float menuX = static_cast<float>(mouseX) / std::max(1, winW) * fbW;
    float menuY = fbH - static_cast<float>(mouseY) / std::max(1, winH) * fbH;
    int hit = _hud ? _hud->hitTestStartMenu(menuX, menuY) : -1;
    _menuHover = hit;

    if (!_menuInputPrimed) {
        _menuUpWasDown = upNow;
        _menuDownWasDown = downNow;
        _menuLeftWasDown = leftNow;
        _menuRightWasDown = rightNow;
        _menuEnterWasDown = enterNow;
        _menuTabWasDown = tabNow;
        _menuEscWasDown = escNow;
        _menuMouseWasDown = mouseNow;
        _menuInputPrimed = true;
        return;
    }

    auto clickFeedback = [&]() {
        if (_audio) _audio->play(SoundId::WeaponSwitch, 0.35f);
    };

    auto applyPeripheral = [&]() {
        const PeripheralInfo& peripheral = getPeripheralInfo(_peripheralIndex);
        _sensitivity = peripheral.sensitivity;
        _crosshairColorIndex = peripheral.crosshair;
        if (_player) _player->setMouseSensitivity(_sensitivity);
        saveSettings();
    };

    auto selectOption = [&](int tab, int option) {
        _menuTab = std::clamp(tab, 0, 4);
        if (_menuTab == 0) {
            _loadoutIndex = std::clamp(option, 0, getLoadoutCount() - 1);
        } else if (_menuTab == 1) {
            _outfitIndex = std::clamp(option, 0, getOutfitCount() - 1);
        } else if (_menuTab == 2) {
            _peripheralIndex = std::clamp(option, 0, getPeripheralCount() - 1);
            applyPeripheral();
        } else if (_menuTab == 3) {
            _sceneIndex = std::clamp(option, 0, getSceneCount() - 1);
            rebuildMap();
            setupLighting();
        } else {
            _difficultyIndex = std::clamp(option, 0, getDifficultyCount() - 1);
        }
        saveSettings();
    };

    int optionCount = 3;
    if (_menuTab == 0) optionCount = getLoadoutCount();
    else if (_menuTab == 1) optionCount = getOutfitCount();
    else if (_menuTab == 2) optionCount = getPeripheralCount();
    else if (_menuTab == 3) optionCount = getSceneCount();
    else optionCount = getDifficultyCount();

    if (upNow && !_menuUpWasDown) {
        _menuFocus = (_menuFocus + 2) % 3;
        clickFeedback();
    }
    if (downNow && !_menuDownWasDown) {
        _menuFocus = (_menuFocus + 1) % 3;
        clickFeedback();
    }
    if (tabNow && !_menuTabWasDown) {
        _menuTab = (_menuTab + 1) % 5;
        _menuFocus = 1;
        clickFeedback();
    }

    if (_menuFocus == 0) {
        if (leftNow && !_menuLeftWasDown) {
            _operatorIndex = (_operatorIndex + getOperatorCount() - 1) % getOperatorCount();
            saveSettings(); clickFeedback();
        }
        if (rightNow && !_menuRightWasDown) {
            _operatorIndex = (_operatorIndex + 1) % getOperatorCount();
            saveSettings(); clickFeedback();
        }
    } else if (_menuFocus == 1) {
        int selected = _menuTab == 0 ? _loadoutIndex
                    : _menuTab == 1 ? _outfitIndex
                    : _menuTab == 2 ? _peripheralIndex
                    : _menuTab == 3 ? _sceneIndex : _difficultyIndex;
        if (leftNow && !_menuLeftWasDown) {
            selectOption(_menuTab, (selected + optionCount - 1) % optionCount);
            clickFeedback();
        }
        if (rightNow && !_menuRightWasDown) {
            selectOption(_menuTab, (selected + 1) % optionCount);
            clickFeedback();
        }
    }

    if (enterNow && !_menuEnterWasDown) {
        startMatch();
        return;
    }
    if (escNow && !_menuEscWasDown) {
        _quitRequested = true;
        return;
    }

    if (mouseNow && !_menuMouseWasDown) {
        if (hit == 30) {
            startMatch();
            return;
        }
        if (hit >= 60 && hit < 63) {
            _menuFocus = 0;
            _operatorIndex = hit - 60;
            saveSettings();
            clickFeedback();
        } else if (hit >= 70 && hit < 75) {
            _menuTab = hit - 70;
            _menuFocus = 1;
            clickFeedback();
        } else if (hit >= 100) {
            int tab = (hit - 100) / 10;
            int option = (hit - 100) % 10;
            _menuFocus = 1;
            selectOption(tab, option);
            clickFeedback();
        }
    }

    _menuUpWasDown = upNow;
    _menuDownWasDown = downNow;
    _menuLeftWasDown = leftNow;
    _menuRightWasDown = rightNow;
    _menuEnterWasDown = enterNow;
    _menuTabWasDown = tabNow;
    _menuEscWasDown = escNow;
    _menuMouseWasDown = mouseNow;
}

void Game::startMatch() {
    if (!_inMenu) return;

    _inMenu = false;
    _menuHover = -1;
    _paused = false;
    _round = 1;
    _kills = 0;
    _headshotKills = 0;
    _shotsFired = 0;
    _shotsHit = 0;
    _deaths = 0;
    _scoreboardOpen = false;
    _roundState = RoundState::Playing;
    _roundTimer = 0.0f;
    _roundTimeLeft = _roundTimeLimit;
    _buyPhaseTimer = 8.0f;
    _spaceWasDown = false;
    _escWasDown = false;
    _money = 1000;
    _moneyPopupTimer = 0.0f;
    _moneyPopupAmount = 0;
    _lastRoundReward = 0;
    _lossStreak = 0;
    _buyMenuOpen = false;
    _buyMenuHover = -1;
    _buyKeyWasDown = false;
    _buyMouseWasDown = false;
    _roundRewardGranted = false;
    for (bool& down : _buyChoiceDown) down = false;

    _bombPlanted = false;
    _wonByBomb = false;
    _bombDefused = false;
    _bombPos = glm::vec3(0);
    _bombTimer = 0.0f;
    _bombBeepTimer = 0.0f;
    _plantProgress = 0.0f;

    _decals.clear();
    _particles.clear();
    _tracers.clear();
    _grenadeProjectiles.clear();

    resetActors();
    _grenadeKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_G) == GLFW_PRESS;
    _flashKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_H) == GLFW_PRESS;
    _smokeKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_V) == GLFW_PRESS;
    _flashAlpha = 0.0f;
    _smokeClouds.clear();

    setupLighting();
    _hud->onRestart();
    _app->captureCursor();
    saveSettings();
}

void Game::resetActors() {
    delete _player;
    _player = new FPSController(this, _playerSpawn);
    _player->setMouseSensitivity(_sensitivity);

    delete _weaponSys;
    _weaponSys = new WeaponSystem(this);

    for (auto* e : _enemies) delete e;
    _enemies.clear();
    const DifficultyInfo& difficulty = getDifficultyInfo(_difficultyIndex);
    int enemyCount = std::min(difficulty.enemyCount,
                              static_cast<int>(_enemySpawns.size()));
    for (int i = 0; i < enemyCount; i++) {
        EnemyType type = EnemyType::Rifleman;
        if (i == 0 || i == 5) type = EnemyType::Heavy;
        else if (i == 2 || i == 6) type = EnemyType::Scout;
        else if (i == 1) type = EnemyType::Sniper;
        else if (i == 3) type = EnemyType::Shotgunner;
        _enemies.push_back(new EnemyAI(this, _enemySpawns[i], i, type));
    }

    applyMatchSetup();
}

void Game::applyMatchSetup() {
    const LoadoutInfo& loadout = getLoadoutInfo(_loadoutIndex);
    const OperatorInfo& op = getOperatorInfo(_operatorIndex);

    _player->setProfile(op.maxHealth, static_cast<float>(op.speedPercent) / 100.0f,
                        loadout.armor);
    _weaponSys->applyLoadout(loadout.primaryIndex);
    _grenadeCount = loadout.grenades;
    _flashCount = loadout.flashes;
    _smokeCount = loadout.smokes;
}

void Game::returnToMenu() {
    if (_inMenu) return;
    _paused = false;
    _inMenu = true;
    _buyMenuOpen = false;
    _buyMenuHover = -1;
    _buyMouseWasDown = false;
    _moneyPopupTimer = 0.0f;
    _menuFocus = 0;
    _menuTab = 0;
    _menuHover = -1;
    _menuInputPrimed = false;
    _menuMouseWasDown = false;
    _scoreboardOpen = false;
    if (_weaponSys) _weaponSys->cancelScope();
    if (_player) _player->resetMouseLook();
    _app->releaseCursor();
}

bool Game::isInBuyZone() const {
    if (!_player) return false;
    glm::vec3 p = _player->getPosition();
    return p.z > 18.0f && fabsf(p.x) < 12.0f;
}

void Game::setBuyMenuOpen(bool open) {
    if (_buyMenuOpen == open) return;
    _buyMenuOpen = open;
    _buyMenuHover = -1;
    if (open) {
        _buyMouseWasDown = glfwGetMouseButton(_app->getWindow(),
                                              GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (_weaponSys) _weaponSys->cancelScope();
        if (_player) _player->resetMouseLook();
        _app->releaseCursor();
    } else {
        _buyMouseWasDown = false;
        if (!_inMenu && !_paused) _app->captureCursor();
    }
}

void Game::updateBuyMenuInput() {
    auto* window = _app->getWindow();
    bool bNow = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;
    bool escNow = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    if ((bNow && !_buyKeyWasDown) || escNow) {
        setBuyMenuOpen(false);
        _buyKeyWasDown = bNow;
        if (escNow) _escWasDown = true;
        for (bool& down : _buyChoiceDown) down = false;
        return;
    }

    int winW = 1, winH = 1, fbW = 1, fbH = 1;
    glfwGetWindowSize(window, &winW, &winH);
    glfwGetFramebufferSize(window, &fbW, &fbH);
    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    float buyX = static_cast<float>(mouseX) / std::max(1, winW) * fbW;
    float buyY = fbH - static_cast<float>(mouseY) / std::max(1, winH) * fbH;
    _buyMenuHover = _hud ? _hud->hitTestBuyMenu(buyX, buyY) : -1;

    bool mouseNow = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    if (mouseNow && !_buyMouseWasDown && _buyMenuHover >= 0) {
        buyItem(_buyMenuHover);
    }
    _buyMouseWasDown = mouseNow;

    int keys[10] = {GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3, GLFW_KEY_4,
                    GLFW_KEY_5, GLFW_KEY_6, GLFW_KEY_7, GLFW_KEY_8,
                    GLFW_KEY_9, GLFW_KEY_0};
    for (int i = 0; i < 10; i++) {
        bool down = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        if (down && !_buyChoiceDown[i]) buyItem(i);
        _buyChoiceDown[i] = down;
    }
    _buyKeyWasDown = bNow;
}

bool Game::buyItem(int item) {
    static const int costs[10] = {650, 300, 200, 300, 2700, 1800, 4750, 1500, 3100, 700};
    if (item < 0 || item >= 10 || _money < costs[item]) return false;

    if (item == 0) {
        if (!_player || _player->getArmor() >= 100) return false;
        _player->buyArmor();
    } else if (item == 1) {
        if (_grenadeCount >= 4) return false;
        _grenadeCount++;
    } else if (item == 2) {
        if (_flashCount >= 2) return false;
        _flashCount++;
    } else if (item == 3) {
        if (_smokeCount >= 2) return false;
        _smokeCount++;
    } else if (item == 9) {
        if (!_weaponSys || !_weaponSys->buySidearm(6)) return false;
    } else {
        if (!_weaponSys || !_weaponSys->buyPrimary(item - 3)) return false;
    }

    _money -= costs[item];
    if (_audio) _audio->play(SoundId::WeaponSwitch, 0.4f);
    return true;
}

void Game::awardRound(bool won) {
    if (_roundRewardGranted) return;
    _roundRewardGranted = true;

    int reward = 0;
    if (won) {
        reward = 3000;
        _lossStreak = 0;
    } else {
        static const int lossRewards[5] = {1400, 1900, 2400, 2900, 3400};
        _lossStreak = std::min(_lossStreak + 1, 5);
        reward = lossRewards[_lossStreak - 1];
    }
    _money = std::min(16000, _money + reward);
    _lastRoundReward = reward;
    _moneyPopupTimer = 2.4f;
    _moneyPopupAmount = reward;
    setBuyMenuOpen(false);
}

void Game::render() {
    renderSky();
    render3D();
    if (!_inMenu) _weaponSys->renderViewModel();
    renderHUD();
}

void Game::updateSystemInput() {
    auto* window = _app->getWindow();

    bool escNow = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    if (escNow && !_escWasDown) {
        _paused = !_paused;
        if (_paused && _weaponSys) _weaponSys->cancelScope();
        if (_player) _player->resetMouseLook();
    }
    _escWasDown = escNow;

    if (!_paused) {
        _quitKeyWasDown = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
        _restartKeyWasDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        _sensDownWasDown = glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS;
        _sensUpWasDown = glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS;
        _muteKeyWasDown = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
        _volDownWasDown = glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS;
        _volUpWasDown = glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS;
        _colorKeyWasDown = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
        _mainMenuKeyWasDown = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
        _scoreboardOpen = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
        return;
    }

    _scoreboardOpen = false;

    bool qNow = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
    bool rNow = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    bool menuNow = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
    bool sensDownNow = glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS;
    bool sensUpNow = glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS;
    bool muteNow = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
    bool volDownNow = glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS;
    bool volUpNow = glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS;
    bool colorNow = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;

    if (qNow && !_quitKeyWasDown) _quitRequested = true;
    if (menuNow && !_mainMenuKeyWasDown) {
        returnToMenu();
        return;
    }
    if (rNow && !_restartKeyWasDown) {
        _quitKeyWasDown = qNow;
        _restartKeyWasDown = rNow;
        _mainMenuKeyWasDown = menuNow;
        _sensDownWasDown = sensDownNow;
        _sensUpWasDown = sensUpNow;
        _muteKeyWasDown = muteNow;
        _volDownWasDown = volDownNow;
        _volUpWasDown = volUpNow;
        _colorKeyWasDown = colorNow;
        restart();
        return;
    }
    if (sensDownNow && !_sensDownWasDown) adjustSensitivity(-0.01f);
    if (sensUpNow && !_sensUpWasDown) adjustSensitivity(0.01f);
    if (muteNow && !_muteKeyWasDown) toggleMute();
    if (volDownNow && !_volDownWasDown) adjustVolume(-0.05f);
    if (volUpNow && !_volUpWasDown) adjustVolume(0.05f);
    if (colorNow && !_colorKeyWasDown) cycleCrosshairColor();

    _quitKeyWasDown = qNow;
    _restartKeyWasDown = rNow;
    _mainMenuKeyWasDown = menuNow;
    _sensDownWasDown = sensDownNow;
    _sensUpWasDown = sensUpNow;
    _muteKeyWasDown = muteNow;
    _volDownWasDown = volDownNow;
    _volUpWasDown = volUpNow;
    _colorKeyWasDown = colorNow;
}

void Game::togglePause() {
    _paused = !_paused;
    if (_paused && _weaponSys) _weaponSys->cancelScope();
    if (_player) _player->resetMouseLook();
}

float Game::getSensitivity() const {
    return _sensitivity;
}

void Game::adjustSensitivity(float delta) {
    _sensitivity = std::clamp(_sensitivity + delta, 0.02f, 0.30f);
    if (_player) _player->setMouseSensitivity(_sensitivity);
    saveSettings();
}

void Game::adjustVolume(float delta) {
    _masterVolume = std::clamp(_masterVolume + delta, 0.0f, 1.0f);
    _muted = false;
    if (_audio) _audio->setMasterVolume(_masterVolume);
    saveSettings();
}

void Game::toggleMute() {
    _muted = !_muted;
    if (_audio) _audio->setMasterVolume(_muted ? 0.0f : _masterVolume);
    saveSettings();
}

const char* Game::getCrosshairColorName() const {
    static const char* names[4] = {"GREEN", "WHITE", "YELLOW", "CYAN"};
    return names[_crosshairColorIndex % 4];
}

glm::vec3 Game::getCrosshairColor() const {
    static const glm::vec3 colors[4] = {
        glm::vec3(0.20f, 1.00f, 0.30f),
        glm::vec3(0.92f, 0.94f, 0.90f),
        glm::vec3(1.00f, 0.78f, 0.25f),
        glm::vec3(0.35f, 0.85f, 1.00f),
    };
    return colors[_crosshairColorIndex % 4];
}

void Game::cycleCrosshairColor() {
    _crosshairColorIndex = (_crosshairColorIndex + 1) % 4;
    saveSettings();
}

void Game::renderSky() {
    auto* window = _app->getWindow();
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_FOG);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);

    const int bands = 48;
    const SceneInfo& scene = getSceneInfo(_sceneIndex);
    glm::vec3 top = scene.skyTop;
    glm::vec3 horizon = scene.skyHorizon;

    glBegin(GL_QUADS);
    for (int i = 0; i < bands; i++) {
        float t0 = static_cast<float>(i) / bands;
        float t1 = static_cast<float>(i + 1) / bands;
        glm::vec3 c0 = glm::mix(top, horizon, std::min(1.0f, t0 * 1.35f));
        glm::vec3 c1 = glm::mix(top, horizon, std::min(1.0f, t1 * 1.35f));

        float y0 = h * (1.0f - t1);
        float y1 = h * (1.0f - t0);

        glColor3f(c0.r, c0.g, c0.b);
        glVertex2f(0, y0);
        glVertex2f(w, y0);
        glColor3f(c1.r, c1.g, c1.b);
        glVertex2f(w, y1);
        glVertex2f(0, y1);
    }
    glEnd();

    float ui = h / 720.0f;
    float ox = w * scene.orbX;
    float oy = h * scene.orbY;
    float radius = scene.orbRadius * ui;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int pass = 0; pass < 2; pass++) {
        float r = pass == 0 ? radius * 2.4f : radius;
        float alpha = pass == 0 ? 0.10f : 0.72f;
        glColor4f(scene.orbColor.r, scene.orbColor.g, scene.orbColor.b, alpha);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(ox, oy);
        for (int i = 0; i <= 32; i++) {
            float a = static_cast<float>(i) / 32.0f * 2.0f * M_PI;
            glVertex2f(ox + cosf(a) * r, oy + sinf(a) * r);
        }
        glEnd();
    }
    glDisable(GL_BLEND);

    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void Game::render3D() {
    auto* window = _app->getWindow();
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    glm::mat4 proj = glm::perspective(glm::radians(_weaponSys->getFOV()), aspect, 0.08f, 260.0f);
    glLoadMatrixf(&proj[0][0]);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glm::vec3 camPos;
    glm::vec3 target;
    if (_inMenu) {
        float t = static_cast<float>(glfwGetTime()) * 0.035f;
        camPos = glm::vec3(cosf(t) * 21.0f, 14.0f, sinf(t) * 21.0f);
        target = glm::vec3(0, 1.5f, -4.0f);
    } else {
        camPos = _player->getPosition();
        target = camPos + _player->getForward();
    }
    glm::mat4 view = glm::lookAt(camPos, target, glm::vec3(0, 1, 0));
    glLoadMatrixf(&view[0][0]);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_FOG);

    if (_mapDisplayList == 0) buildStaticMap();
    if (_mapDisplayList != 0) glCallList(_mapDisplayList);

    // === Bullet holes ===
    renderDecals();

    // === Enemies ===
    if (!_inMenu) {
        for (auto* enemy : _enemies) {
            enemy->render();
        }
    }

    // === Live grenades ===
    if (!_grenadeProjectiles.empty()) {
        Material fragMat({0.035f,0.045f,0.030f}, {0.160f,0.200f,0.110f},
                         {0.120f,0.120f,0.100f}, 12.0f);
        Material flashMat({0.10f,0.10f,0.11f}, {0.62f,0.62f,0.58f},
                          {0.35f,0.35f,0.33f}, 20.0f);
        Material smokeMat({0.08f,0.08f,0.075f}, {0.38f,0.40f,0.36f},
                          {0.22f,0.24f,0.21f}, 8.0f);
        for (const auto& g : _grenadeProjectiles) {
            const Material& mat = g.type == GrenadeType::Flash ? flashMat
                               : g.type == GrenadeType::Smoke ? smokeMat : fragMat;
            MeshBuilder::drawBox(g.position, glm::vec3(0.15f), mat);
            if (g.fuse < 0.9f && fmodf(g.fuse, 0.22f) < 0.11f) {
                Color blink = g.type == GrenadeType::Flash
                    ? Color(1.0f, 0.96f, 0.68f, 0.98f)
                    : g.type == GrenadeType::Smoke
                        ? Color(0.75f, 0.92f, 0.72f, 0.90f)
                        : Color(1.0f, 0.20f, 0.10f, 0.95f);
                MeshBuilder::drawBoxFlat(g.position + glm::vec3(0, 0.09f, 0),
                                         glm::vec3(0.035f), blink);
            }
        }
    }

    // === Planted C4 ===
    if (_bombPlanted) {
        Material c4Mat({0.040f,0.040f,0.035f}, {0.180f,0.180f,0.160f},
                       {0.080f,0.080f,0.070f}, 6.0f);
        MeshBuilder::drawBox(_bombPos, glm::vec3(0.34f, 0.18f, 0.26f), c4Mat);
        MeshBuilder::drawBox(_bombPos + glm::vec3(0.10f, 0.16f, 0.04f),
                             glm::vec3(0.025f, 0.18f, 0.025f), Materials::DarkMetal());
        if (fmodf(_bombTimer, 0.6f) < 0.3f) {
            MeshBuilder::drawBoxFlat(_bombPos + glm::vec3(0, 0.10f, 0.05f),
                                     glm::vec3(0.05f),
                                     Color(1.0f, 0.12f, 0.06f, 0.95f));
        }
    }

    // === Tracers, blood and impact dust ===
    renderEffects();
    renderSmoke();

    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
}

void Game::drawFloorLetter(char letter, float x, float z, float cell, const Color& color) {
    static const unsigned char A[5] = {0x7E,0x11,0x11,0x11,0x7E};
    static const unsigned char B[5] = {0x7F,0x49,0x49,0x49,0x36};
    const unsigned char* glyph = (letter == 'A') ? A : B;

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_QUADS);
    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
            if (!(glyph[col] & (1 << row))) continue;
            float x0 = x + col * cell;
            float z0 = z + row * cell;
            glVertex3f(x0, 0.012f, z0);
            glVertex3f(x0 + cell, 0.012f, z0);
            glVertex3f(x0 + cell, 0.012f, z0 + cell);
            glVertex3f(x0, 0.012f, z0 + cell);
        }
    }
    glEnd();
}

void Game::renderStaticGeometry() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    // === Floor ===
    Material floorA = Materials::SandFloor();
    Material floorB = Materials::SandFloorAlt();
    floorA.texture = Textures::get(Textures::Id::Floor);
    floorB.texture = Textures::get(Textures::Id::Floor);
    MeshBuilder::drawGridFloor(
        glm::vec3(0, 0, 0), 60.0f, 60.0f, 4.0f,
        floorA, floorB, 0.002f
    );

    // Worn concrete strips down the three lanes
    Material laneMat = Materials::ConcreteFloor();
    laneMat.texture = Textures::get(Textures::Id::Concrete);
    MeshBuilder::drawPlane(glm::vec3(0, 0.006f, 1.0f), 6.1f, 25.8f, laneMat);
    MeshBuilder::drawPlane(glm::vec3(-23, 0.006f, -4), 13.6f, 35.8f, laneMat);
    MeshBuilder::drawPlane(glm::vec3( 23, 0.006f, -4), 13.6f, 35.8f, laneMat);

    // Soft contact shadows under crates and barrels so props read as grounded.
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (const auto& wall : _walls) {
        if (wall.isBarrel) {
            MeshBuilder::drawPlaneFlat(
                glm::vec3(wall.position.x + 0.10f, 0.004f, wall.position.z + 0.08f),
                wall.size.x * 1.35f, wall.size.z * 1.35f,
                Color(0.02f, 0.018f, 0.015f, 0.32f));
        } else if (wall.isCrate) {
            MeshBuilder::drawPlaneFlat(
                glm::vec3(wall.position.x + 0.12f, 0.004f, wall.position.z + 0.08f),
                wall.size.x * 1.25f, wall.size.z * 1.25f,
                Color(0.02f, 0.018f, 0.015f, 0.30f));
        } else if (wall.isSandbag) {
            MeshBuilder::drawPlaneFlat(
                glm::vec3(wall.position.x + 0.10f, 0.004f, wall.position.z + 0.08f),
                wall.size.x * 1.20f, wall.size.z * 1.30f,
                Color(0.02f, 0.018f, 0.015f, 0.28f));
        }
    }

    // Faint dust / gravel patches break up the repetitive floor tiles.
    MeshBuilder::drawPlaneFlat(glm::vec3(-7, 0.005f, 3), 7.0f, 3.0f, Color(0.34f, 0.30f, 0.24f, 0.18f));
    MeshBuilder::drawPlaneFlat(glm::vec3( 9, 0.005f, -8), 5.0f, 4.0f, Color(0.34f, 0.30f, 0.24f, 0.16f));
    MeshBuilder::drawPlaneFlat(glm::vec3(-24, 0.005f, 18), 6.0f, 4.0f, Color(0.34f, 0.30f, 0.24f, 0.16f));
    MeshBuilder::drawPlaneFlat(glm::vec3( 20, 0.005f, 20), 5.0f, 3.0f, Color(0.34f, 0.30f, 0.24f, 0.16f));

    // Big painted A/B site letters on the floor.
    drawFloorLetter('A', -28.2f, -28.0f, 0.42f, Color(0.52f, 0.06f, 0.04f, 0.55f));
    drawFloorLetter('B',  26.2f, -28.0f, 0.42f, Color(0.05f, 0.16f, 0.48f, 0.55f));

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);

    // === Walls, crates and barrels ===
    for (const auto& wall : _walls) {
        if (wall.isBarrel) {
            Material barrelMat = Materials::Barrel();
            barrelMat.texture = Textures::get(Textures::Id::Metal);
            MeshBuilder::drawBarrel(wall.position, wall.barrelRadius,
                                    wall.size.y, barrelMat);
            continue;
        }

        if (wall.isCrate) {
            Material crateBody = Materials::Crate();
            Material crateFrame = Materials::CrateFrame();
            crateBody.texture = Textures::get(Textures::Id::Wood);
            crateFrame.texture = Textures::get(Textures::Id::Wood);
            MeshBuilder::drawCrate(wall.position, wall.size.x,
                                   crateBody, crateFrame);
            continue;
        }

        if (wall.isSandbag) {
            Material sand = Materials::Sandbag();
            sand.texture = Textures::get(Textures::Id::Cloth);
            sand.textureScale = 0.6f;
            int layers = std::max(1, static_cast<int>(wall.size.y / 0.30f + 0.5f));
            for (int layer = 0; layer < layers; layer++) {
                float y = 0.15f + layer * 0.30f;
                float zShift = (layer % 2 == 0) ? 0.02f : -0.02f;
                for (int side = -1; side <= 1; side += 2) {
                    MeshBuilder::drawBox(
                        glm::vec3(wall.position.x + side * wall.size.x * 0.25f,
                                  y, wall.position.z + zShift),
                        glm::vec3(wall.size.x * 0.5f - 0.03f, 0.27f, wall.size.z),
                        sand);
                }
            }
            continue;
        }

        Material mat = wallMaterial(wall.type, wall.position);
        switch (wall.type) {
            case WallType::Sandstone:
            case WallType::SandstoneLight:
                mat.texture = Textures::get(Textures::Id::Sandstone);
                break;
            case WallType::Plaster:
                mat.texture = Textures::get(Textures::Id::Plaster);
                break;
            case WallType::Brick:
                mat.texture = Textures::get(Textures::Id::Brick);
                break;
            case WallType::Concrete:
                mat.texture = Textures::get(Textures::Id::Concrete);
                break;
            case WallType::Metal:
                mat.texture = Textures::get(Textures::Id::Metal);
                break;
            default:
                break;
        }
        MeshBuilder::drawBox(wall.position, wall.size, mat);

        // Dark baseboard and cap give the walls architectural detail.
        // Elevated lintels get a cap but no floor-level baseboard.
        float baseY = 0.07f;
        if (wall.aabb.min.y < 0.1f) {
            MeshBuilder::drawBox(glm::vec3(wall.position.x, baseY, wall.position.z),
                                 glm::vec3(wall.size.x + 0.06f, 0.14f, wall.size.z + 0.06f),
                                 Materials::Curb());
        }

        float topY = wall.position.y + wall.size.y * 0.5f + 0.05f;
        MeshBuilder::drawBox(glm::vec3(wall.position.x, topY, wall.position.z),
                             glm::vec3(wall.size.x + 0.10f, 0.10f, wall.size.z + 0.10f),
                             Materials::Curb());

        // Subtle stone-course seams across tall walls.
        if (wall.size.y > 2.6f) {
            Material seam = mat;
            seam.diffuse *= 0.82f;
            seam.ambient *= 0.82f;
            float h1 = wall.size.y / 3.0f;
            float h2 = wall.size.y * 2.0f / 3.0f;
            for (float bandY : {h1, h2}) {
                MeshBuilder::drawBox(glm::vec3(wall.position.x, bandY, wall.position.z),
                                     glm::vec3(wall.size.x + 0.015f, 0.035f, wall.size.z + 0.015f),
                                     seam);
            }
        }
    }

    // Site tarps mark A (red) and B (blue) on top of the stacked crates.
    Material tarpA({0.220f,0.045f,0.035f}, {0.620f,0.140f,0.100f}, {0.040f,0.020f,0.015f}, 2.0f);
    Material tarpB({0.035f,0.070f,0.180f}, {0.120f,0.240f,0.560f}, {0.040f,0.040f,0.060f}, 2.0f);
    tarpA.texture = Textures::get(Textures::Id::Cloth);
    tarpB.texture = Textures::get(Textures::Id::Cloth);
    tarpA.textureScale = 0.8f;
    tarpB.textureScale = 0.8f;
    MeshBuilder::drawBox(glm::vec3(-24, 2.93f, -26), glm::vec3(1.25f, 0.06f, 1.25f), tarpA);
    MeshBuilder::drawBox(glm::vec3( 24, 2.93f, -26), glm::vec3(1.25f, 0.06f, 1.25f), tarpB);

    glEnable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
}

void Game::renderDecals() {
    if (_decals.empty()) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);

    for (const auto& d : _decals) {
        MeshBuilder::drawDecal(d.position, d.normal, d.size,
                               Color(0.38f, 0.35f, 0.31f, 0.55f),
                               Color(0.035f, 0.030f, 0.025f, 0.92f));
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
}

void Game::renderEffects() {
    auto* player = _player;
    if (!player) return;

    bool anyTracer = false;
    for (const auto& t : _tracers) {
        if (t.age < t.life) { anyTracer = true; break; }
    }

    if (anyTracer) {
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        glLineWidth(2.0f);
        glBegin(GL_LINES);
        for (const auto& t : _tracers) {
            float a = 1.0f - t.age / t.life;
            glColor4f(1.0f, 0.82f, 0.42f, a * 0.85f);
            glVertex3f(t.start.x, t.start.y, t.start.z);
            glVertex3f(t.end.x, t.end.y, t.end.z);
        }
        glEnd();

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    if (!_particles.empty()) {
        glm::vec3 forward = player->getForward();
        glm::vec3 right = player->getRight();
        glm::vec3 up = glm::normalize(glm::cross(right, forward));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);

        for (const auto& p : _particles) {
            float a = 1.0f - p.age / p.life;
            Color c = p.color;
            c.a *= a;
            MeshBuilder::drawBillboardQuad(p.position, right, up,
                                           p.size, p.size, c);
        }

        glDisable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
}

void Game::renderSmoke() {
    if (_smokeClouds.empty() || !_player) return;

    glm::vec3 right = _player->getRight();
    glm::vec3 up(0, 1, 0);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    for (const auto& cloud : _smokeClouds) {
        float grow = std::min(1.0f, cloud.age / 1.5f);
        float fadeIn = std::min(1.0f, cloud.age / 0.5f);
        float fadeOut = std::min(1.0f, (cloud.life - cloud.age) / 2.2f);
        float opacity = fadeIn * std::max(0.0f, fadeOut);
        float radius = cloud.radius * grow;

        for (int i = 0; i < 38; i++) {
            float h1 = fabsf(fmodf(sinf((i + 1) * 12.9898f +
                                       cloud.seed * 0.017f) * 43758.5453f, 1.0f));
            float h2 = fabsf(fmodf(sinf((i + 1) * 78.233f +
                                       cloud.seed * 0.031f) * 24634.6345f, 1.0f));
            float h3 = fabsf(fmodf(sinf((i + 1) * 37.719f +
                                       cloud.seed * 0.053f) * 15327.231f, 1.0f));
            float angle = static_cast<float>(i) * 2.399963f + h1 * 0.8f;
            float rr = radius * (0.18f + 0.82f * h2);
            glm::vec3 center = cloud.position +
                glm::vec3(cosf(angle) * rr, (h3 - 0.5f) * 1.7f, sinf(angle) * rr);
            float size = (1.05f + 1.35f * h1) * (0.65f + 0.35f * grow);
            float alpha = (0.070f + 0.095f * h2) * opacity;
            float shade = 0.48f + 0.055f * h3;
            MeshBuilder::drawBillboardQuad(center, right, up, size, size,
                                           Color(shade, shade + 0.01f,
                                                 shade - 0.01f, alpha));
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Game::updateEffects(float delta) {
    for (auto& d : _decals) d.age += delta;
    _decals.erase(std::remove_if(_decals.begin(), _decals.end(),
        [](const BulletDecal& d) { return d.age >= d.life; }), _decals.end());

    for (auto& t : _tracers) t.age += delta;
    _tracers.erase(std::remove_if(_tracers.begin(), _tracers.end(),
        [](const TracerEffect& t) { return t.age >= t.life; }), _tracers.end());

    for (auto& p : _particles) {
        p.age += delta;
        p.velocity.y -= 9.0f * delta;
        p.position += p.velocity * delta;
        if (p.position.y < 0.02f) {
            p.position.y = 0.02f;
            p.velocity.y = 0;
            p.velocity.x *= 0.6f;
            p.velocity.z *= 0.6f;
        }
    }
    _particles.erase(std::remove_if(_particles.begin(), _particles.end(),
        [](const BloodParticle& p) { return p.age >= p.life; }), _particles.end());

    for (auto& cloud : _smokeClouds) cloud.age += delta;
    _smokeClouds.erase(std::remove_if(_smokeClouds.begin(), _smokeClouds.end(),
        [](const SmokeCloud& c) { return c.age >= c.life; }), _smokeClouds.end());

    _flashAlpha = std::max(0.0f, _flashAlpha - delta * 0.42f);
}

void Game::spawnBulletImpact(const glm::vec3& point, const glm::vec3& normal) {
    BulletDecal decal;
    decal.position = point;
    decal.normal = normal;
    decal.size = 0.055f + static_cast<float>(rand() % 30) / 1000.0f;
    _decals.push_back(decal);
    if (_decals.size() > 90) _decals.erase(_decals.begin());

    // Dust puffs kicked off the wall
    for (int i = 0; i < 4; i++) {
        BloodParticle p;
        p.position = point + normal * 0.03f;
        glm::vec3 rnd(static_cast<float>(rand() % 100 - 50) / 100.0f,
                      static_cast<float>(rand() % 100 - 20) / 100.0f,
                      static_cast<float>(rand() % 100 - 50) / 100.0f);
        p.velocity = normal * 0.7f + rnd * 0.8f;
        p.life = 0.30f + static_cast<float>(rand() % 20) / 100.0f;
        p.size = 0.030f + static_cast<float>(rand() % 20) / 1000.0f;
        p.color = Color(0.66f, 0.61f, 0.52f, 0.55f);
        _particles.push_back(p);
    }
    if (_particles.size() > 300) _particles.erase(_particles.begin());
}

void Game::spawnBlood(const glm::vec3& point, const glm::vec3& dir) {
    for (int i = 0; i < 7; i++) {
        BloodParticle p;
        p.position = point + glm::vec3(static_cast<float>(rand() % 20 - 10) / 200.0f,
                                       static_cast<float>(rand() % 20 - 10) / 200.0f,
                                       static_cast<float>(rand() % 20 - 10) / 200.0f);
        glm::vec3 rnd(static_cast<float>(rand() % 200 - 100) / 100.0f,
                      static_cast<float>(rand() % 160 - 40) / 100.0f,
                      static_cast<float>(rand() % 200 - 100) / 100.0f);
        p.velocity = dir * 0.8f + rnd * 1.4f;
        p.life = 0.35f + static_cast<float>(rand() % 30) / 100.0f;
        p.size = 0.028f + static_cast<float>(rand() % 25) / 1000.0f;
        p.color = Color(0.30f + static_cast<float>(rand() % 10) / 100.0f,
                        0.02f, 0.02f, 0.9f);
        _particles.push_back(p);
    }
    if (_particles.size() > 300) _particles.erase(_particles.begin());
}

void Game::spawnTracer(const glm::vec3& start, const glm::vec3& end) {
    TracerEffect t;
    t.start = start;
    t.end = end;
    _tracers.push_back(t);
    if (_tracers.size() > 40) _tracers.erase(_tracers.begin());
}

void Game::throwGrenade() {
    throwGrenadeProjectile(GrenadeType::Frag);
}

void Game::throwFlashbang() {
    throwGrenadeProjectile(GrenadeType::Flash);
}

void Game::throwSmoke() {
    throwGrenadeProjectile(GrenadeType::Smoke);
}

void Game::throwGrenadeProjectile(GrenadeType type) {
    if (!_player || _player->isDead()) return;
    int& count = type == GrenadeType::Flash ? _flashCount
               : type == GrenadeType::Smoke ? _smokeCount : _grenadeCount;
    if (count <= 0) return;

    count--;
    if (auto* audio = getAudio()) audio->play(SoundId::GrenadeThrow, 0.6f);

    glm::vec3 forward = _player->getForward();
    GrenadeProjectile g;
    g.position = _player->getPosition() + forward * 0.45f + glm::vec3(0, -0.10f, 0);
    g.velocity = forward * 16.0f + glm::vec3(0, 2.5f, 0);
    g.fuse = type == GrenadeType::Flash ? 1.9f
           : type == GrenadeType::Smoke ? 2.0f : 2.2f;
    g.spin = static_cast<float>(rand() % 360);
    g.type = type;
    _grenadeProjectiles.push_back(g);
}

void Game::throwEnemyGrenade(const glm::vec3& from, const glm::vec3& target,
                             EnemyAI* owner) {
    glm::vec3 flat = target - from;
    flat.y = 0.0f;
    float dist = glm::length(flat);
    if (dist < 2.0f || dist > 24.0f) return;

    float flight = std::clamp(dist / 8.0f, 0.9f, 1.6f);
    glm::vec3 jitter(static_cast<float>(rand() % 200 - 100) / 100.0f, 0.0f,
                     static_cast<float>(rand() % 200 - 100) / 100.0f);
    GrenadeProjectile g;
    g.position = from + glm::vec3(0.0f, 1.45f, 0.0f);
    g.velocity = (flat + jitter) / flight;
    g.velocity.y = 10.0f * flight - 1.45f / flight;
    g.fuse = flight + 2.0f;
    g.type = GrenadeType::Frag;
    g.owner = owner;
    _grenadeProjectiles.push_back(g);
    if (auto* audio = getAudio()) audio->play(SoundId::GrenadeThrow, 0.5f);
}

bool Game::grenadeBlocked(const glm::vec3& pos) const {
    const float r = 0.13f;
    for (const auto& wall : _walls) {
        const auto& a = wall.aabb;
        if (pos.x > a.min.x - r && pos.x < a.max.x + r &&
            pos.y > a.min.y - r && pos.y < a.max.y + r &&
            pos.z > a.min.z - r && pos.z < a.max.z + r) {
            return true;
        }
    }
    return false;
}

void Game::updateGrenades(float delta) {
    for (size_t i = 0; i < _grenadeProjectiles.size();) {
        GrenadeProjectile& g = _grenadeProjectiles[i];
        g.fuse -= delta;
        g.velocity.y -= 20.0f * delta;

        glm::vec3 next = g.position;
        glm::vec3 dx(g.velocity.x * delta, 0, 0);
        if (!grenadeBlocked(next + dx)) next += dx;
        else g.velocity.x *= -0.35f;

        glm::vec3 dz(0, 0, g.velocity.z * delta);
        if (!grenadeBlocked(next + dz)) next += dz;
        else g.velocity.z *= -0.35f;

        float dy = g.velocity.y * delta;
        glm::vec3 yNext(next.x, next.y + dy, next.z);
        if (!grenadeBlocked(yNext)) next = yNext;
        else g.velocity.y *= -0.35f;

        if (next.y < 0.12f) {
            next.y = 0.12f;
            if (g.velocity.y < 0.0f) g.velocity.y = -g.velocity.y * 0.35f;
            g.velocity.x *= 0.7f;
            g.velocity.z *= 0.7f;
        }

        g.position = next;
        if (g.fuse <= 0.0f) {
            if (g.type == GrenadeType::Flash) detonateFlash(g.position);
            else if (g.type == GrenadeType::Smoke) detonateSmoke(g.position);
            else explodeGrenade(g.position, true, g.owner == nullptr, g.owner);
            _grenadeProjectiles.erase(_grenadeProjectiles.begin() + i);
        } else {
            i++;
        }
    }
}

void Game::detonateFlash(const glm::vec3& pos) {
    if (auto* audio = getAudio()) audio->play(SoundId::Flash, 1.0f);
    auto blockedByWall = [&](const glm::vec3& target) {
        glm::vec3 d = target - pos;
        float dist = glm::length(d);
        if (dist < 0.01f) return false;
        Ray ray{pos, glm::normalize(d)};
        for (const auto& wall : _walls) {
            float hit = 0;
            if (ray.intersects(wall.aabb, &hit) && hit < dist - 0.1f) return true;
        }
        return false;
    };

    for (auto* enemy : _enemies) {
        if (enemy->isDead()) continue;
        glm::vec3 eye = enemy->getEyePosition();
        float dist = glm::length(eye - pos);
        if (dist > 14.0f || blockedByWall(eye)) continue;
        float strength = std::clamp(1.0f - dist / 14.0f, 0.12f, 1.0f);
        enemy->flash(1.1f + strength * 2.3f);
    }

    auto* player = _player;
    if (player && !player->isDead()) {
        glm::vec3 eye = player->getPosition();
        float dist = glm::length(eye - pos);
        if (dist < 14.0f && !blockedByWall(eye)) {
            glm::vec3 toFlash = pos - eye;
            toFlash.y = 0;
            glm::vec3 look = player->getForward();
            look.y = 0;
            float facing = 0.0f;
            if (glm::length(toFlash) > 0.01f && glm::length(look) > 0.01f) {
                facing = glm::dot(glm::normalize(toFlash), glm::normalize(look));
            }
            float strength = std::clamp(1.0f - dist / 14.0f, 0.10f, 1.0f);
            float facingFactor = 0.28f + 0.72f * std::max(0.0f, facing);
            _flashAlpha = std::max(_flashAlpha, std::clamp(strength * facingFactor, 0.18f, 0.95f));
        }
    }

    for (int i = 0; i < 14; i++) {
        BloodParticle p;
        p.position = pos + glm::vec3(static_cast<float>(rand() % 30 - 15) / 100.0f,
                                     static_cast<float>(rand() % 20) / 100.0f,
                                     static_cast<float>(rand() % 30 - 15) / 100.0f);
        float a = static_cast<float>(rand() % 360) * M_PI / 180.0f;
        float speed = 1.5f + static_cast<float>(rand() % 400) / 100.0f;
        p.velocity = glm::vec3(cosf(a) * speed, 1.5f + static_cast<float>(rand() % 250) / 100.0f,
                               sinf(a) * speed);
        p.life = 0.30f + static_cast<float>(rand() % 40) / 100.0f;
        p.size = 0.05f + static_cast<float>(rand() % 40) / 1000.0f;
        p.color = Color(1.0f, 0.96f, 0.80f, 0.75f);
        _particles.push_back(p);
    }
    if (_particles.size() > 300) _particles.erase(_particles.begin());
}

void Game::detonateSmoke(const glm::vec3& pos) {
    SmokeCloud cloud;
    cloud.position = glm::vec3(pos.x, 1.05f, pos.z);
    cloud.age = 0.0f;
    cloud.life = 15.0f;
    cloud.radius = 3.2f;
    cloud.seed = static_cast<unsigned int>(rand());
    _smokeClouds.push_back(cloud);

    if (auto* audio = getAudio()) audio->play(SoundId::Smoke, 0.85f);

    for (int i = 0; i < 10; i++) {
        BloodParticle p;
        p.position = cloud.position + glm::vec3(static_cast<float>(rand() % 50 - 25) / 100.0f,
                                                static_cast<float>(rand() % 20) / 100.0f,
                                                static_cast<float>(rand() % 50 - 25) / 100.0f);
        float a = static_cast<float>(rand() % 360) * M_PI / 180.0f;
        p.velocity = glm::vec3(cosf(a) * 1.3f, 0.35f, sinf(a) * 1.3f);
        p.life = 0.7f + static_cast<float>(rand() % 50) / 100.0f;
        p.size = 0.10f + static_cast<float>(rand() % 40) / 1000.0f;
        p.color = Color(0.55f, 0.56f, 0.53f, 0.24f);
        _particles.push_back(p);
    }
    if (_particles.size() > 300) _particles.erase(_particles.begin());
}

float Game::getSmokeScreenAlpha() const {
    if (!_player) return 0.0f;
    float best = 0.0f;
    glm::vec3 eye = _player->getPosition();
    for (const auto& cloud : _smokeClouds) {
        if (cloud.age < 0.25f) continue;
        float grow = std::min(1.0f, cloud.age / 1.3f);
        float radius = cloud.radius * grow;
        float dist = glm::length(eye - cloud.position);
        if (dist < radius * 1.35f) {
            best = std::max(best, std::clamp((1.0f - dist / (radius * 1.35f)) * 0.62f,
                                              0.0f, 0.62f));
        }
    }
    return best;
}

bool Game::smokeBlocksSight(const glm::vec3& from, const glm::vec3& to) const {
    glm::vec3 d = to - from;
    float dd = glm::dot(d, d);
    if (dd < 0.0001f) return false;

    for (const auto& cloud : _smokeClouds) {
        if (cloud.age < 0.35f) continue;
        float grow = std::min(1.0f, cloud.age / 1.3f);
        float radius = cloud.radius * grow * 0.92f;
        float t = std::clamp(glm::dot(cloud.position - from, d) / dd, 0.0f, 1.0f);
        glm::vec3 closest = from + d * t;
        if (glm::length(closest - cloud.position) < radius) return true;
    }
    return false;
}

void Game::explodeGrenade(const glm::vec3& pos, bool hurtPlayer,
                          bool creditKill, EnemyAI* owner) {
    auto* player = _player;
    if (auto* audio = getAudio()) audio->play(SoundId::Explosion, 1.0f);

    auto blockedByWall = [&](const glm::vec3& target) {
        glm::vec3 d = target - pos;
        float dist = glm::length(d);
        if (dist < 0.01f) return false;
        Ray ray{pos, glm::normalize(d)};
        for (const auto& wall : _walls) {
            float hit = 0;
            if (ray.intersects(wall.aabb, &hit) && hit < dist - 0.1f) return true;
        }
        return false;
    };

    for (auto* enemy : _enemies) {
        if (enemy->isDead() || enemy == owner) continue;
        glm::vec3 eye = enemy->getEyePosition();
        float dist = glm::length(eye - pos);
        if (dist > 8.0f || blockedByWall(eye)) continue;

        int damage = std::max(8, static_cast<int>(120.0f * (1.0f - dist / 8.0f)));
        bool killed = enemy->takeDamage(damage, false);
        if (creditKill) {
            onHit(false, killed);
            if (killed) addKill("FRAG", false);
        }
        enemy->alert(pos);
    }

    if (hurtPlayer && player && !player->isDead()) {
        glm::vec3 eye = player->getPosition();
        float dist = glm::length(eye - pos);
        if (dist < 7.0f && !blockedByWall(eye)) {
            int damage = std::max(4, static_cast<int>(58.0f * (1.0f - dist / 7.0f)));
            player->takeDamage(static_cast<float>(damage), pos);
        }
    }

    for (int i = 0; i < 26; i++) {
        BloodParticle p;
        p.position = pos + glm::vec3(static_cast<float>(rand() % 30 - 15) / 100.0f,
                                     static_cast<float>(rand() % 20) / 100.0f,
                                     static_cast<float>(rand() % 30 - 15) / 100.0f);
        float a = static_cast<float>(rand() % 360) * M_PI / 180.0f;
        float speed = 2.0f + static_cast<float>(rand() % 500) / 100.0f;
        p.velocity = glm::vec3(cosf(a) * speed, 2.5f + static_cast<float>(rand() % 300) / 100.0f,
                                sinf(a) * speed);
        p.life = 0.35f + static_cast<float>(rand() % 40) / 100.0f;
        p.size = 0.05f + static_cast<float>(rand() % 70) / 1000.0f;
        p.color = Color(1.0f, 0.35f + static_cast<float>(rand() % 30) / 100.0f, 0.06f, 0.9f);
        _particles.push_back(p);
    }
    for (int i = 0; i < 12; i++) {
        BloodParticle p;
        p.position = pos + glm::vec3(static_cast<float>(rand() % 60 - 30) / 100.0f,
                                     static_cast<float>(rand() % 20) / 100.0f,
                                     static_cast<float>(rand() % 60 - 30) / 100.0f);
        p.velocity = glm::vec3(static_cast<float>(rand() % 200 - 100) / 100.0f,
                               0.8f + static_cast<float>(rand() % 100) / 100.0f,
                               static_cast<float>(rand() % 200 - 100) / 100.0f);
        p.life = 0.8f + static_cast<float>(rand() % 50) / 100.0f;
        p.size = 0.12f + static_cast<float>(rand() % 80) / 1000.0f;
        p.color = Color(0.34f, 0.32f, 0.29f, 0.55f);
        _particles.push_back(p);
    }

    BloodParticle flash;
    flash.position = pos;
    flash.velocity = glm::vec3(0);
    flash.life = 0.12f;
    flash.size = 0.55f;
    flash.color = Color(1.0f, 0.80f, 0.38f, 0.95f);
    _particles.push_back(flash);

    if (_particles.size() > 300) _particles.erase(_particles.begin());

    BulletDecal scorch;
    scorch.position = glm::vec3(pos.x, 0.02f, pos.z);
    scorch.normal = glm::vec3(0, 1, 0);
    scorch.size = 1.3f;
    scorch.life = 18.0f;
    _decals.push_back(scorch);
    if (_decals.size() > 90) _decals.erase(_decals.begin());
}

void Game::registerShot(bool hit) {
    _shotsFired++;
    if (hit) _shotsHit++;
}

void Game::updateBomb(float delta) {
    if (_bombPlanted) {
        _bombTimer -= delta;
        if (_bombTimer <= 0.0f) {
            detonateBomb();
            return;
        }

        _bombBeepTimer -= delta;
        if (_bombBeepTimer <= 0.0f) {
            float interval = 1.0f;
            if (_bombTimer <= 6.0f) interval = 0.16f;
            else if (_bombTimer <= 14.0f) interval = 0.28f;
            else if (_bombTimer <= 24.0f) interval = 0.48f;
            else if (_bombTimer <= 32.0f) interval = 0.72f;
            _bombBeepTimer = interval;

            if (_audio && _player && !_player->isDead()) {
                float dist = glm::length(_player->getPosition() - _bombPos);
                float gain = std::clamp(0.92f - dist / 32.0f, 0.22f, 0.92f);
                _audio->play(SoundId::BombBeep, gain);
            }
        }
        return;
    }

    if (!_player || _player->isDead()) {
        _plantProgress = 0.0f;
        return;
    }

    int site = getBombSite();
    bool fNow = glfwGetKey(_app->getWindow(), GLFW_KEY_F) == GLFW_PRESS;
    if (site != 0 && fNow) {
        _plantProgress += delta;
        if (_plantProgress >= 3.0f) {
            _plantProgress = 0.0f;
            _bombPlanted = true;
            _wonByBomb = false;
            glm::vec3 p = _player->getPosition();
            _bombPos = glm::vec3(p.x, 0.18f, p.z);
            _bombTimer = 40.0f;
            _bombBeepTimer = 0.0f;
            if (auto* audio = getAudio()) audio->play(SoundId::WeaponSwitch, 0.5f);
            for (auto* enemy : _enemies) enemy->alert(_bombPos);
        }
    } else {
        _plantProgress = 0.0f;
    }
}

void Game::detonateBomb() {
    if (!_bombPlanted) return;
    glm::vec3 pos = _bombPos;
    _bombPlanted = false;
    _bombTimer = 0.0f;
    _wonByBomb = true;
    _bombDefused = false;
    explodeGrenade(pos, false);
    _roundState = RoundState::Won;
    _roundTimer = 0.0f;
    awardRound(true);
}

void Game::onBombDefused() {
    if (!_bombPlanted) return;
    _bombPlanted = false;
    _bombTimer = 0.0f;
    _bombBeepTimer = 0.0f;
    _bombDefused = true;
    _roundState = RoundState::Lost;
    _roundTimer = 0.0f;
    awardRound(false);
    if (_weaponSys) _weaponSys->cancelScope();
}

float Game::getDefuseProgress() const {
    if (!_bombPlanted) return 0.0f;
    float progress = 0.0f;
    for (auto* enemy : _enemies) {
        if (!enemy->isDead()) {
            progress = std::max(progress, enemy->getDefuseTimer() / 7.0f);
        }
    }
    return std::min(1.0f, progress);
}

int Game::getBombSite() const {
    if (!_player) return 0;
    glm::vec3 p = _player->getPosition();
    if (p.x >= -30.0f && p.x <= -16.0f && p.z >= -30.0f && p.z <= -22.0f) return 1;
    if (p.x >= 16.0f && p.x <= 30.0f && p.z >= -30.0f && p.z <= -22.0f) return 2;
    return 0;
}

void Game::notifyGunshot() {
    auto* player = _player;
    if (!player) return;
    for (auto* enemy : _enemies) {
        enemy->alert(player->getPosition());
    }
}

void Game::onHit(bool headshot, bool killed) {
    if (_hud) _hud->onHit(headshot, killed);

    double now = glfwGetTime();
    if (_audio && now - _lastHitSoundTime > 0.045) {
        _lastHitSoundTime = now;
        _audio->play(headshot ? SoundId::Headshot : SoundId::Hit, headshot ? 0.9f : 0.75f);
    }
}

void Game::addKill(const std::string& weaponName, bool headshot,
                   const std::string& victimType) {
    _kills++;
    if (headshot) _headshotKills++;
    _money = std::min(16000, _money + 300);
    _moneyPopupTimer = 1.4f;
    _moneyPopupAmount = 300;
    if (_hud) _hud->addKillFeed(weaponName, headshot, victimType);
}

void Game::restart() {
    _round++;
    _kills = 0;
    _headshotKills = 0;
    _shotsFired = 0;
    _shotsHit = 0;
    _deaths = 0;
    _scoreboardOpen = false;
    _roundState = RoundState::Playing;
    _roundTimer = 0.0f;
    _roundTimeLeft = _roundTimeLimit;
    _buyPhaseTimer = 8.0f;
    _spaceWasDown = false;
    _paused = false;
    _moneyPopupTimer = 0.0f;
    setBuyMenuOpen(false);
    _buyKeyWasDown = false;
    _roundRewardGranted = false;
    for (bool& down : _buyChoiceDown) down = false;

    resetActors();

    _decals.clear();
    _particles.clear();
    _tracers.clear();
    _grenadeProjectiles.clear();
    _grenadeKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_G) == GLFW_PRESS;
    _flashKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_H) == GLFW_PRESS;
    _smokeKeyWasDown = glfwGetKey(_app->getWindow(), GLFW_KEY_V) == GLFW_PRESS;
    _flashAlpha = 0.0f;
    _smokeClouds.clear();

    _bombPlanted = false;
    _wonByBomb = false;
    _bombDefused = false;
    _bombPos = glm::vec3(0);
    _bombTimer = 0.0f;
    _bombBeepTimer = 0.0f;
    _plantProgress = 0.0f;

    if (_hud) _hud->onRestart();
}

void Game::renderHUD() {
    if (_hud) _hud->render();
}

int Game::getEnemiesAlive() const {
    int alive = 0;
    for (auto* e : _enemies) {
        if (!e->isDead()) alive++;
    }
    return alive;
}

int Game::getEnemyTotal() const {
    return std::min(getDifficultyInfo(_difficultyIndex).enemyCount,
                    static_cast<int>(_enemySpawns.size()));
}

int Game::getWidth() const {
    int w, h;
    glfwGetFramebufferSize(_app->getWindow(), &w, &h);
    return w;
}

int Game::getHeight() const {
    int w, h;
    glfwGetFramebufferSize(_app->getWindow(), &w, &h);
    return h;
}
