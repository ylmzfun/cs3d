#include "Core/Game.h"
#include "Core/App.h"
#include "Player/FPSController.h"
#include "Weapons/WeaponSystem.h"
#include "Enemy/EnemyAI.h"
#include "UI/GameHUD.h"
#include <GLFW/glfw3.h>

#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

Game::Game(App* app) : _app(app) {}

Game::~Game() {
    delete _player;
    delete _weaponSys;
    delete _hud;
    for (auto* e : _enemies) delete e;
}

Material Game::wallMaterial(WallType type) const {
    switch (type) {
        case WallType::Concrete: return Materials::Concrete();
        case WallType::Brick:    return Materials::Brick();
        case WallType::Plaster:  return Materials::Plaster();
        case WallType::Crate:    return Materials::Crate();
        case WallType::Metal:    return Materials::DarkMetal();
        case WallType::Wood:     return Materials::Wood();
    }
    return Materials::Concrete();
}

void Game::addWall(float x, float z, float sx, float sz, WallType type) {
    const float WH = 3.0f;
    WallData w;
    w.position = glm::vec3(x, WH * 0.5f, z);
    w.size = glm::vec3(sx, WH, sz);
    w.type = type;
    w.aabb.min = glm::vec3(x - sx * 0.5f, 0, z - sz * 0.5f);
    w.aabb.max = glm::vec3(x + sx * 0.5f, WH, z + sz * 0.5f);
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

void Game::addCrate(float x, float z, float size) {
    WallData w;
    w.position = glm::vec3(x, size * 0.5f, z);
    w.size = glm::vec3(size, size, size);
    w.type = WallType::Crate;
    w.aabb.min = glm::vec3(x - size * 0.5f, 0, z - size * 0.5f);
    w.aabb.max = glm::vec3(x + size * 0.5f, size, z + size * 0.5f);
    _walls.push_back(w);
}

void Game::init() {
    setupLighting();
    generateMap();

    _player = new FPSController(this, _playerSpawn);
    _weaponSys = new WeaponSystem(this);
    _hud = new GameHUD(this);

    for (size_t i = 0; i < _enemySpawns.size(); i++) {
        _enemies.push_back(new EnemyAI(this, _enemySpawns[i], static_cast<int>(i)));
    }
}

void Game::setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    // Ambient — soft blue-grey sky light
    GLfloat ambient[]  = {0.25f, 0.28f, 0.35f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);

    // Directional key light (sun)
    GLfloat lightPos[]   = {-30.0f, 40.0f, -20.0f, 0.0f};  // directional
    GLfloat lightDiff[]  = {0.85f, 0.80f, 0.70f, 1.0f};     // warm sunlight
    GLfloat lightSpec[]  = {0.40f, 0.38f, 0.35f, 1.0f};
    GLfloat lightAmb[]   = {0.05f, 0.05f, 0.06f, 1.0f};

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  lightDiff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpec);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  lightAmb);

    // Enable specular for shiny surfaces
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);

    // Fog for atmosphere
    glEnable(GL_FOG);
    GLfloat fogColor[] = {0.35f, 0.38f, 0.45f, 1.0f};
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 40.0f);
    glFogf(GL_FOG_END, 120.0f);
}

void Game::generateMap() {
    const float MAP = 60.0f;
    const float WT = 0.5f;  // wall thickness
    const float H = MAP * 0.5f;

    // ========================================
    // Floor — checkered tiles
    // ========================================

    // ========================================
    // Outer walls — concrete
    // ========================================
    addWall(0, -H, MAP, WT, WallType::Concrete);
    addWall(0,  H, MAP, WT, WallType::Concrete);
    addWall(-H, 0, WT, MAP, WallType::Concrete);
    addWall( H, 0, WT, MAP, WallType::Concrete);

    // ========================================
    // Interior layout — more realistic CS style
    // ========================================

    // Central divider (creates "mid" lane)
    addWall(0, -10, WT, 12, WallType::Brick);
    addWall(0,   6, WT, 8, WallType::Brick);

    // A-site (left side)
    addWall(-16, -18, 8, WT, WallType::Plaster);
    addWall(-22, -12, WT, 10, WallType::Plaster);
    addWall(-12, -24, 4, WT, WallType::Brick);

    // B-site (right side)
    addWall(16, -18, 8, WT, WallType::Plaster);
    addWall(22, -12, WT, 10, WallType::Plaster);
    addWall(12, -24, 4, WT, WallType::Brick);

    // Side corridors
    addWall(-20, 2, WT, 12, WallType::Concrete);
    addWall( 20, 2, WT, 12, WallType::Concrete);

    // Upper area
    addWall(-10, 18, 10, WT, WallType::Plaster);
    addWall( 10, 18, 10, WT, WallType::Plaster);
    addWall(0,  24, 6, WT, WallType::Brick);

    // Small room (back)
    addWall(-6, 20, WT, 6, WallType::Concrete);
    addWall( 6, 20, WT, 6, WallType::Concrete);
    addWall(0, 16, 6, WT, WallType::Concrete);

    // ========================================
    // Crates — scattered cover
    // ========================================
    float cs = 1.6f;
    addCrate(-8, -20, cs);  addCrate(-10, -20, cs);
    addCrate( 8, -20, cs);  addCrate( 10, -20, cs);
    addCrate(-8,  20, cs);  addCrate( 8,  20, cs);
    addCrate(-24, -22, cs); addCrate( 24, -22, cs);
    addCrate(-24,  22, cs); addCrate( 24,  22, cs);
    addCrate(-14, -4, cs);  addCrate(14, -4, cs);
    addCrate(0, -2, cs);    addCrate(-4, -2, cs);
    addCrate(4, -2, cs);
    addCrate(-18, 14, cs);  addCrate(18, 14, cs);

    // ========================================
    // Barrels — visual variety
    // ========================================
    addBarrel(-20, -25, 0.5f, 1.2f);
    addBarrel( 20, -25, 0.5f, 1.2f);
    addBarrel(-25,  20, 0.5f, 1.2f);
    addBarrel( 25,  20, 0.5f, 1.2f);
    addBarrel(-6,   5, 0.5f, 1.2f);
    addBarrel( 6,   5, 0.5f, 1.2f);
    addBarrel( 0,  10, 0.5f, 1.2f);
    addBarrel(-12,  10, 0.5f, 1.2f);
    addBarrel( 12,  10, 0.5f, 1.2f);

    // ========================================
    // Spawn points
    // ========================================
    _playerSpawn = glm::vec3(0, 1.7f, 26);
    _enemySpawns = {
        glm::vec3(-16, 1.7f, -16), glm::vec3(16, 1.7f, -16),
        glm::vec3(-16, 1.7f, 16),  glm::vec3(16, 1.7f, 16),
        glm::vec3(-26, 1.7f, 0),   glm::vec3(26, 1.7f, 0),
        glm::vec3(0, 1.7f, -20),
    };
}

void Game::update(float delta) {
    _player->update(delta);
    _weaponSys->update(delta);

    for (auto* enemy : _enemies) enemy->update(delta);

    _hud->update(delta);

    // Restart on SPACE when dead
    if (_player->isDead()) {
        static bool spaceWasDown = false;
        auto* window = _app->getWindow();
        bool spaceNow = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (spaceNow && !spaceWasDown) {
            restart();
        }
        spaceWasDown = spaceNow;
        return;
    }

    bool allDead = true;
    for (auto* enemy : _enemies) {
        if (!enemy->isDead()) { allDead = false; break; }
    }
    if (allDead && !_enemies.empty()) {
        for (size_t i = 0; i < _enemies.size(); i++) {
            delete _enemies[i];
            _enemies[i] = new EnemyAI(this, _enemySpawns[i], static_cast<int>(i));
        }
    }
}

void Game::render() {
    render3D();

    // First-person weapon model (between world and HUD)
    _weaponSys->renderViewModel();

    renderHUD();
}

void Game::render3D() {
    auto* window = _app->getWindow();
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    glViewport(0, 0, width, height);

    // Projection
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = static_cast<float>(width) / static_cast<float>(height);
    glm::mat4 proj = glm::perspective(glm::radians(65.0f), aspect, 0.1f, 200.0f);
    glLoadMatrixf(&proj[0][0]);

    // View
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    auto camPos = _player->getPosition();
    auto target = camPos + _player->getForward();
    glm::mat4 view = glm::lookAt(camPos, target, glm::vec3(0, 1, 0));
    glLoadMatrixf(&view[0][0]);

    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // === Floor — checkered tile ===
    MeshBuilder::drawGridFloor(
        glm::vec3(0, 0, 0), 60.0f, 60.0f, 2.0f,
        Materials::ConcreteFloor(),
        Material({0.06f,0.06f,0.07f}, {0.30f,0.30f,0.33f}, {0.02f,0.02f,0.02f}, 1.0f),
        0.001f
    );

    // === Walls ===
    for (const auto& wall : _walls) {
        Material mat = wallMaterial(wall.type);

        if (wall.isBarrel) {
            MeshBuilder::drawBarrel(wall.position, wall.barrelRadius,
                                     wall.size.y, Materials::Barrel());
        } else {
            MeshBuilder::drawBox(wall.position, wall.size, mat);
        }
    }

    // === Wall trims (thin colored strips at top of each wall) ===
    Material trimMat({0.04f,0.04f,0.05f}, {0.20f,0.20f,0.22f}, {0.1f,0.1f,0.1f}, 4.0f);
    glEnable(GL_LIGHTING);
    for (const auto& wall : _walls) {
        if (wall.isBarrel) continue;
        float topY = wall.position.y + wall.size.y * 0.5f;
        MeshBuilder::drawBox(
            glm::vec3(wall.position.x, topY + 0.05f, wall.position.z),
            glm::vec3(wall.size.x, 0.12f, wall.size.z),
            trimMat
        );
    }

    // === Enemies ===
    for (auto* enemy : _enemies) {
        enemy->render();
    }

    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
}

void Game::renderHUD() {
    _hud->render();
}

void Game::addKill() {
    _kills++;
    _hud->onKill();
}

void Game::restart() {
    // Reset kills
    _kills = 0;

    // Delete and recreate player
    delete _player;
    _player = new FPSController(this, _playerSpawn);

    // Delete and recreate all enemies
    for (auto* e : _enemies) delete e;
    _enemies.clear();
    for (size_t i = 0; i < _enemySpawns.size(); i++) {
        _enemies.push_back(new EnemyAI(this, _enemySpawns[i], static_cast<int>(i)));
    }

    // Reset weapon (recreate to clear state)
    delete _weaponSys;
    _weaponSys = new WeaponSystem(this);

    // Reset HUD kill counter
    _hud->onRestart();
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
